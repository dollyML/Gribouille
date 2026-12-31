import { t, tr } from '../i18n';
import { CLOTHES, COLORS, dress } from '../data/clothes';
import { type Face, type Framing, OVAL, cutHead, cutOval, findFace, loadVision, openPhoto } from '../photo/vision';
import { type PageMaker, go, link } from '../router';
import { photoLook, state } from '../state';
import { Actor } from '../ui/actor';
import { h } from '../ui/dom';
import { icon } from '../ui/icons';
import { sketch } from '../ui/sketch';
import { button, choice, heading } from './parts';

const busy = (text: string): HTMLElement => h('div', { class: 'busy', role: 'status' }, h('span', { class: 'pencil', 'aria-hidden': 'true' }), h('p', {}, text));

let run = 0;
/** Reçoit une photo, d'où qu'elle vienne, et avance jusqu'aux vêtements (ou au cadrage à la main). */
async function receive(source: Blob | HTMLCanvasElement, host: HTMLElement, retry: (message: string) => void): Promise<void> {
  const mine = ++run;
  const stale = () => mine !== run || !host.isConnected;
  host.replaceChildren(busy(t.searchingFace));
  let canvas: HTMLCanvasElement;
  try {
    canvas = source instanceof HTMLCanvasElement ? source : await openPhoto(source);
  } catch {
    if (!stale()) retry(t.notAnImage);
    return;
  }
  let face: Face | null = null;
  let head = null;
  try {
    face = await findFace(canvas);
    if (stale()) return;
    if (face) {
      host.replaceChildren(busy(t.cutting));
      await new Promise((resolve) => setTimeout(resolve, 60)); // laisse le message s'afficher avant le calcul
      head = await cutHead(canvas, face);
    }
  } catch (error) {
    // Modèle introuvable ou appareil trop ancien : le cadrage à la main marche toujours.
    console.warn(error);
  }
  if (stale()) return;
  state.photo = { canvas, face, head, framing: null, clothes: state.photo?.clothes ?? 0, color: state.photo?.color ?? 4 };
  go(head ? 'habits' : 'cadrer');
}

export const choosePhoto: PageMaker = () => {
  loadVision().catch(() => {});
  const host = h('div', {});
  const input = (accept: string | undefined) => {
    const el = h('input', { type: 'file', accept, hidden: true });
    el.addEventListener('change', () => {
      const file = el.files?.[0];
      if (file) void receive(file, host, show);
    });
    return el;
  };
  // Sur téléphone, « image/* » ouvre la galerie ; une liste d'extensions ouvre l'explorateur de fichiers.
  const gallery = input('image/*');
  const files = input('.jpg,.jpeg,.png,.webp,.gif,.bmp,.avif,.heic');
  const show = (message = '') =>
    host.replaceChildren(
      heading(t.whichPhoto),
      message && h('p', { class: 'note', role: 'alert' }, message),
      h('div', { class: 'choices three' },
        choice({ big: true, onclick: () => gallery.click(), color: '#ffd95c', picture: icon('gallery', 96, '#9bcdff'), title: t.gallery }),
        choice({ big: true, href: link('camera'), color: '#ff9db5', picture: icon('camera', 96, '#ff9db5'), title: t.camera }),
        choice({ big: true, onclick: () => files.click(), color: '#9bcdff', picture: icon('files', 96, '#ffd95c'), title: t.files }),
      ),
      h('p', { class: 'small' }, t.photoTip),
      h('p', { class: 'small' }, t.photoPrivate),
      gallery,
      files,
    );
  show();
  // On peut aussi laisser tomber une photo sur la page.
  host.addEventListener('dragover', (e) => e.preventDefault());
  host.addEventListener('drop', (e) => {
    e.preventDefault();
    const file = e.dataTransfer?.files[0];
    if (file) void receive(file, host, show);
  });
  return { back: '', el: host, leave: () => void run++ };
};

export const cameraPage: PageMaker = () => {
  loadVision().catch(() => {});
  const host = h('div', { class: 'camera-page' });
  let stream: MediaStream | null = null;
  let left = false;
  const stop = () => {
    stream?.getTracks().forEach((track) => track.stop());
    stream = null;
  };
  const failed = (message: string) =>
    host.replaceChildren(heading(t.camera), h('p', { class: 'note', role: 'alert' }, message), h('div', { class: 'actions' }, button(t.otherPhoto, () => go('photo')), button(t.tryAgain, () => void open(), 'main')));
  const open = async () => {
    host.replaceChildren(busy(t.openingCamera));
    try {
      if (!navigator.mediaDevices) throw new DOMException('', 'NotFoundError');
      const opened = await navigator.mediaDevices.getUserMedia({ video: { facingMode: 'user', width: { ideal: 1280 }, height: { ideal: 960 } } });
      if (left) return opened.getTracks().forEach((track) => track.stop());
      stream = opened;
    } catch (error) {
      if (!left) failed(error instanceof DOMException && error.name === 'NotAllowedError' ? t.cameraBlocked : t.cameraMissing);
      return;
    }
    const video = h('video', { autoplay: true, playsinline: true, class: 'viewfinder' });
    video.muted = true;
    video.srcObject = stream;
    const shoot = button(t.takePhoto, () => {
      if (!video.videoWidth) return;
      // La photo est retournée comme dans le miroir, pour ressembler à ce qu'on vient de voir.
      const canvas = document.createElement('canvas');
      canvas.width = video.videoWidth;
      canvas.height = video.videoHeight;
      const ctx = canvas.getContext('2d')!;
      ctx.scale(-1, 1);
      ctx.drawImage(video, -canvas.width, 0);
      stop();
      void receive(canvas, host, failed);
    }, 'main');
    shoot.disabled = true;
    video.addEventListener('playing', () => (shoot.disabled = false), { once: true });
    host.replaceChildren(heading(t.smile), sketch(h('div', { class: 'photo-frame' }, video)), h('div', { class: 'actions' }, shoot));
  };
  void open();
  return {
    back: 'photo',
    el: host,
    leave: () => {
      left = true;
      run++;
      stop();
    },
  };
};

export const framePage: PageMaker = () => {
  const { photo } = state;
  if (!photo) return 'photo';
  const { canvas, face } = photo;
  const limits = { min: Math.min(canvas.width, canvas.height) * 0.12, max: Math.max(canvas.width, canvas.height) * 1.1 };
  const framing: Framing = photo.framing ?? (face
    ? { x: face.x, y: face.y - face.size * 0.2, width: face.size * 1.28 }
    : { x: canvas.width / 2, y: canvas.height / 2, width: Math.min(canvas.width, canvas.height) * 0.75 });

  const view = h('canvas', { class: 'frame-view', tabindex: '0', role: 'img', 'aria-label': t.frameLabel, width: '640', height: '640' });
  const ctx = view.getContext('2d')!;
  const ovalWidth = 400; // sur une vue de 640 pixels de côté
  const draw = () => {
    const k = ovalWidth / framing.width;
    ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.fillStyle = '#ffffff';
    ctx.fillRect(0, 0, 640, 640);
    ctx.drawImage(canvas, 320 - framing.x * k, 320 - framing.y * k, canvas.width * k, canvas.height * k);
    ctx.beginPath();
    ctx.rect(0, 0, 640, 640);
    ctx.ellipse(320, 320, ovalWidth / 2, (ovalWidth * OVAL) / 2, 0, 0, Math.PI * 2, true);
    ctx.fillStyle = 'rgb(255 255 255 / .72)';
    ctx.fill('evenodd');
    ctx.beginPath();
    ctx.ellipse(320, 320, ovalWidth / 2, (ovalWidth * OVAL) / 2, 0, 0, Math.PI * 2);
    ctx.setLineDash([18, 13]);
    ctx.lineWidth = 6;
    ctx.strokeStyle = '#2c2a35';
    ctx.lineCap = 'round';
    ctx.stroke();
  };
  const change = (dx: number, dy: number, zoom = 1) => {
    framing.width = Math.min(limits.max, Math.max(limits.min, framing.width * zoom));
    framing.x = Math.min(canvas.width, Math.max(0, framing.x + dx));
    framing.y = Math.min(canvas.height, Math.max(0, framing.y + dy));
    draw();
  };

  // Un doigt déplace, deux doigts agrandissent.
  const pointers = new Map<number, { x: number; y: number }>();
  const spread = () => {
    const [a, b] = [...pointers.values()];
    return a && b ? Math.hypot(a.x - b.x, a.y - b.y) : 0;
  };
  view.addEventListener('pointerdown', (e) => {
    view.setPointerCapture(e.pointerId);
    pointers.set(e.pointerId, { x: e.clientX, y: e.clientY });
  });
  view.addEventListener('pointermove', (e) => {
    const before = pointers.get(e.pointerId);
    if (!before) return;
    const gap = spread();
    pointers.set(e.pointerId, { x: e.clientX, y: e.clientY });
    const k = (framing.width / ovalWidth) * (640 / view.clientWidth) / pointers.size;
    change((before.x - e.clientX) * k, (before.y - e.clientY) * k, gap ? gap / (spread() || gap) : 1);
  });
  for (const end of ['pointerup', 'pointercancel'] as const) view.addEventListener(end, (e) => pointers.delete(e.pointerId));
  view.addEventListener('wheel', (e) => {
    e.preventDefault();
    change(0, 0, e.deltaY > 0 ? 1.08 : 1 / 1.08);
  }, { passive: false });
  view.addEventListener('keydown', (e) => {
    const step = framing.width / 30;
    const moves: Record<string, [number, number, number?]> = { ArrowLeft: [step, 0], ArrowRight: [-step, 0], ArrowUp: [0, step], ArrowDown: [0, -step], '+': [0, 0, 1 / 1.08], '=': [0, 0, 1 / 1.08], '-': [0, 0, 1.08] };
    const move = moves[e.key];
    if (!move) return;
    e.preventDefault();
    change(...move);
  });
  draw();
  return {
    back: 'photo',
    el: h('div', { class: 'frame-page' }, heading(t.frameHead), h('p', { class: 'lead' }, photo.head || face ? t.frameText : t.noFace), sketch(h('div', { class: 'photo-frame' }, view)),
      h('div', { class: 'actions' }, button(t.smaller, () => change(0, 0, 1.15)), button(t.bigger, () => change(0, 0, 1 / 1.15)), button(t.done, () => {
        photo.framing = { ...framing };
        photo.head = cutOval(canvas, framing, face);
        go('habits');
      }, 'main'))),
  };
};

export const clothesPage: PageMaker = () => {
  const { photo } = state;
  if (!photo?.head) return photo ? 'cadrer' : 'photo';
  const pet = new Actor({ look: photoLook()!, reveal: true, clickable: true });
  pet.canvas.classList.add('big-pet');
  const thumbs = CLOTHES.map(() => new Actor({ look: photoLook()!, still: true }));
  const headless = photo.head;
  const refresh = () => {
    pet.setLook(photoLook()!);
    thumbs.forEach((thumb, i) => thumb.setLook({ skin: headless.skin, photo: headless, ...dress(CLOTHES[i]!, COLORS[photo.color]!.value) }));
  };
  const radio = (group: string, checked: boolean, label: string, onchange: () => void, content: Node, kind: string) => {
    const input = h('input', { type: 'radio', name: group, checked, 'aria-label': label, onchange });
    return h('label', { class: kind }, input, content);
  };
  const clothes = CLOTHES.map((c, i) =>
    radio('clothes', i === photo.clothes, tr(c.name), () => {
      photo.clothes = i;
      refresh();
      pet.play('hello');
    }, sketch(h('span', { class: 'cloth-card' }, thumbs[i]!.canvas, h('span', {}, tr(c.name)))), 'cloth'),
  );
  const colors = COLORS.map((c, i) =>
    radio('color', i === photo.color, tr(c.name), () => {
      photo.color = i;
      refresh();
    }, sketch(h('span', { class: 'swatch', style: `--marker:${c.value}` }), { radius: 14 }), 'color'),
  );
  refresh();
  return {
    back: 'photo',
    el: h('div', { class: 'studio' },
      h('div', { class: 'studio-pet' }, pet.canvas, button(t.reframe, () => go('cadrer'))),
      h('div', { class: 'studio-form' }, heading(t.chooseClothes),
        h('div', { class: 'clothes', role: 'radiogroup', 'aria-label': t.chooseClothes }, ...clothes),
        h('h2', {}, t.chooseColor),
        h('div', { class: 'colors', role: 'radiogroup', 'aria-label': t.chooseColor }, ...colors),
        h('div', { class: 'actions end' }, button(t.next, () => go('nom/photo'), 'main')))),
  };
};
