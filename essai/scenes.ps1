# ————— Le film, prise par prise —————
Try-It 'arrivee' {
    Stop-Him; Away
    Start-Film 'arrivee'
    Start-Sleep -Milliseconds 600; Fresh Kiro $stars 0; Mark 'lancé'; Start-Sleep 7
    Stop-Film
}
Try-It 'fenetre' {
    Fresh Kiro $climbed
    $note = Notes 'fr'; [W]::Place($note, 880, 400, 600, 590); [void][W]::SetForegroundWindow($note); Start-Sleep 1
    Away; $floor = Feet
    Start-Film 'fenetre'
    Start-Sleep 1
    Menu; Mark 'menu'; Press 77 104 0.9; Press 75 364 0.2; Mark 'grimper'; Away 0.9
    Wait-Up $floor; Mark 'en haut'; Start-Sleep 4
    Shot 'fenetre-film'
    # On la déplace par sa barre de titre, puis on la secoue un peu.
    Go 1190 424 0.9; Start-Sleep -Milliseconds 300; [W]::Down(); Mark 'prise'
    [W]::Straight(840, 330, 1.5); [W]::Straight(1010, 350, 0.55); [W]::Straight(800, 320, 0.55); [W]::Straight(930, 330, 0.5)
    Start-Sleep -Milliseconds 300; [W]::Up(); Mark 'lâchée'; Start-Sleep 2.6
    $b = [W]::Box($note); Go ($b.Right - 42) ($b.Top + 24) 0.9; Start-Sleep -Milliseconds 350; Mark 'fermer'; [W]::Click()
    Start-Sleep -Milliseconds 900; Away 0.8; Start-Sleep 7
    Stop-Film; Close-Notes
}
Try-It 'attrape' {
    Fresh Kiro $climbed
    $note = Notes 'fr'; [W]::Place($note, 880, 400, 600, 590); [void][W]::SetForegroundWindow($note); Start-Sleep 1
    Away
    Start-Film 'attrape'
    Start-Sleep 1
    $b = [W]::Box((Pet)); Go (($b.Left + $b.Right) / 2) ($b.Bottom - 70 * $k) 0.8; Start-Sleep -Milliseconds 250; [W]::Down(); Mark 'prise'
    Go 1660 560 0.6; Go 1300 300 0.9; Start-Sleep -Milliseconds 250; [W]::Up(); Mark 'lâché'
    Start-Sleep 1; Away 0.8; Start-Sleep 5
    $b = [W]::Box((Pet)); Go (($b.Left + $b.Right) / 2) ($b.Bottom - 70 * $k) 0.8; Start-Sleep -Milliseconds 250; [W]::Down(); Mark 'reprise'
    Go 1200 420 0.5; Go 1560 380 0.3; [W]::Up(); Mark 'lancé'
    Start-Sleep 1; Away 0.8; Start-Sleep 5
    Stop-Film; Close-Notes
}
Try-It 'bord' {
    Fresh Kiro $climbed; Away
    Start-Film 'bord'
    Start-Sleep 1; Menu; Press 77 104 0.9; Press 75 364 0.2; Mark 'grimper'; Away 0.9; Start-Sleep 22
    Stop-Film
}
Try-It 'ecrit' {
    Fresh Kiro $stars; Away
    $note = Notes 'fr'; [W]::Place($note, 620, 330, 820, 600); [void][W]::SetForegroundWindow($note)
    Start-Film 'ecrit'
    Start-Sleep 1; Mark 'devant'
    [System.Windows.Forms.SendKeys]::SendWait('^{END}'); foreach ($c in '  - jouer avec Kiro'.ToCharArray()) { [System.Windows.Forms.SendKeys]::SendWait([string]$c); [W]::Dress($note, $script:title); Start-Sleep -Milliseconds 140 }
    Start-Sleep 14
    Stop-Film; Close-Notes
}
Try-It 'musique' {
    Fresh Kiro $stars; Away
    Start-Film 'musique'
    Start-Sleep -Milliseconds 500; $song.PlayLooping(); Mark 'musique'
    Start-Sleep 18
    Menu; Press 77 104 0.9; Press 142 304 0.1; Mark 'danse'; Away 0.8; Start-Sleep 14
    Mark 'silence'; $song.Stop(); Start-Sleep 5
    Stop-Film
}
Try-It 'appel' {
    Fresh Kiro $stars; Away
    Start-Film 'appel'
    Start-Sleep 1; Mark 'sonnerie'
    $call = Start-Process build/Discord.exe "$pwd/build/sonnerie.wav", 6, 7 -WindowStyle Hidden -PassThru
    $call.WaitForExit(); Mark 'raccroché'; Start-Sleep 4
    Stop-Film
}
Try-It 'missions' {
    Fresh Kiro ($stars -replace 'p=0', 'p=90103'); Away
    Start-Film 'missions'
    Start-Sleep 1
    Menu; Mark 'menu'; Press 142 243 3.2; Mark 'album'; Press 206 44 3.2; Mark 'suite'; Press 206 44 2.6; Press 206 44 2.6
    Shut; Away 0.8; Start-Sleep 2
    Stop-Film
}
Try-It 'animal' {
    Fresh Kiro $stars; Away
    Start-Film 'animal'
    Start-Sleep 1
    Menu; Press 77 44 1; Mark 'animal'; Press 77 262 1.6; Press 142 144 1.6; Mark 'garde-robe'
    foreach ($i in 1..4) { Press 206 44 1.5; Mark "surprise $i" }
    Press 77 44 1; Mark 'un autre'; Press 142 85 2; Press 237 104 2; Mark 'dragon'; Press 77 85 0.7; Press 77 85 0.9; Press 206 85 1; Mark 'nommé'
    Away 0.8; Start-Sleep 7
    Stop-Film
}
Try-It 'etudier' {
    Fresh Kiro $stars; Away
    Start-Film 'etudier'
    Start-Sleep 1; Menu; Press 77 44 1; Press 206 262 1.6; Press 142 85 0.3; Mark 'étudier'; Away 0.9; Start-Sleep 10
    Stop-Film
}
Try-It 'nuit' {
    Moment 'nuit'
    Fresh Kiro $stars 14; Away
    Start-Film 'nuit'
    Start-Sleep 2; Menu; Press 206 104 0.4; Mark 'dodo'; Away 0.9; Start-Sleep 9
    Stop-Film
}
Try-It 'au revoir' {
    Moment 'jour'
    Fresh Kiro $stars; Away
    Start-Film 'aurevoir'
    Start-Sleep 1; Menu; Press 206 44 0.1; Mark 'au revoir'; Away 0.8; Start-Sleep 4
    Stop-Film
}

# ————— Les images de la fiche, dans les deux langues —————
function Edge($hash, $lang) {
    Get-Process msedge -ErrorAction Ignore | Stop-Process -Force; Start-Sleep 1
    Start-Process msedge "--no-first-run --disable-features=Translate --hide-crash-restore-bubble --lang=$lang --accept-lang=$lang --start-maximized --app=http://localhost:8123/$hash"; Start-Sleep 9
}
foreach ($lang in 'fr', 'en') {
    $who = @{ fr = 'Kiro'; en = 'En' }[$lang]
    Try-It "images $lang" {
        Fresh $who $climbed
        $note = Notes $lang; [W]::Place($note, 880, 400, 600, 590); [void][W]::SetForegroundWindow($note); Start-Sleep 1
        $floor = Feet; Menu; Press 77 104; Press 75 364 0.2; Away
        Wait-Up $floor; Start-Sleep 1; foreach ($i in 1..7) { Start-Sleep -Milliseconds 900; Shot "$lang-fenetre-$i" }
        Close-Notes; Start-Sleep 4; Wait-Home
        Menu; Away; Shot "$lang-menu"
        Press 142 243 1; Away; Shot "$lang-missions"; Press 206 44 1; Away; Shot "$lang-album-1"; Press 206 44 1; Away; Shot "$lang-album-2"
        Shut; Start-Sleep 4
        $song.PlayLooping(); Start-Sleep 12; foreach ($i in 1..3) { Start-Sleep -Milliseconds 900; Shot "$lang-casque-$i" }
        foreach ($turn in 0, 1) { Menu; Press 77 104; Press 142 304 0.1; Away; Start-Sleep 2; foreach ($i in 1..8) { Start-Sleep -Milliseconds 260; Shot "$lang-danse-$($turn * 8 + $i)" }; Start-Sleep 3 }
        $song.Stop(); Start-Sleep 7
        $call = Start-Process build/Discord.exe "$pwd/build/sonnerie.wav", 6, 3 -WindowStyle Hidden -PassThru
        Start-Sleep 3; foreach ($i in 1..3) { Start-Sleep -Milliseconds 700; Shot "$lang-appel-$i" }; $call.WaitForExit(); Start-Sleep 6
        Menu; Press 77 44; Press 206 262; Away; Shot "$lang-etudier-0"; Press 142 85 0.3; Away; foreach ($i in 1..8) { Start-Sleep -Milliseconds 1500; Shot "$lang-etudier-$i" }
    }
    Try-It "animal $lang" {
        Fresh $who $climbed
        Menu; Press 77 44; Press 77 262; Away; Shot "$lang-animal"; Press 142 144; foreach ($i in 1..8) { Press 206 44 1.2; Shot "$lang-garderobe-$i" }; Press 77 44; Press 142 85; Away; Shot "$lang-animaux"
        Shut; Start-Sleep 2
    }
    Try-It "site $lang" {
        Fresh $who $stars 4
        Edge '' $lang; Away; Shot "$lang-site"
        Stop-Him; Edge '#/atelier' $lang; Away; foreach ($i in 1..8) { Go 228 824; [W]::Click(); Away; Start-Sleep -Milliseconds 900; Shot "$lang-atelier-$i" }
        Get-Process msedge -ErrorAction Ignore | Stop-Process -Force; Start-Sleep 1
    }
    Try-It "nuit $lang" {
        Moment 'nuit'
        Fresh $who $stars 16; Shot "$lang-nuit-1"
        Menu; Press 206 104 0.4; Away; Start-Sleep 9; Shot "$lang-nuit-2"
        Moment 'jour'
    }
}
