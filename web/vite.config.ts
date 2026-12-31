import { defineConfig } from 'vitest/config';

export default defineConfig({
  base: './', // le site vit dans un sous-dossier sur GitHub Pages
  build: { target: 'es2022', chunkSizeWarningLimit: 700 },
  test: { include: ['tests/unit/**/*.test.ts'] },
});
