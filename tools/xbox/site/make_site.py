#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Arara's public page (GitHub Pages): English at the root, Portuguese in pt-br/.

Run: python3 tools/xbox/site/make_site.py <output folder>
It copies the README pictures and writes index.html, pt-br/index.html, robots.txt, sitemap.xml and
llms.txt. The text follows README.md: change both together.
"""
import html, json, shutil, sys
from pathlib import Path

BASE = "https://uaibrain-lab.github.io/Arara/"
REPO = "https://github.com/uaibrain-lab/Arara"
HUB = REPO + "/tree/feature/universal-hub"
RELEASES = REPO + "/releases"
ROADMAP = REPO + "/blob/feature/universal-hub/docs/arara-navigation-roadmap.md"
CREDITS = REPO + "/tree/feature/universal-hub#credits-and-original-projects"
PICTURES = ["arara-card.png", "platforms.png", "settings-emulators.png", "settings-playstation.png",
            "settings-playstation-buttons.png"]
LATEST = "0.5.0.2"
UPDATED = "2026-12-30"

TEXT = {
    "en": {
        "lang": "en", "path": "", "other": "pt-br/", "other_label": "Português",
        "title": "Arara for Xbox: Switch, PS2, Xbox 360 and classic consoles on Xbox Series X|S Dev Mode",
        "description": "Arara is a free, open source emulation hub for Xbox Series X|S in Developer Mode: "
                       "Nintendo Switch, PlayStation 2, Xbox 360, God of War III and classic consoles in one library.",
        "tagline": "One library. Multiple systems.",
        "lead": "A free, open source gaming and emulation hub for Xbox Series X and Series S in Developer Mode, "
                "made for a controller and a TV.",
        "download": "Download the latest release", "source": "Source code on GitHub", "roadmap": "Roadmap",
        "status": f"Test releases: Arara {LATEST} is the latest package, made for testing on an Xbox Series S. "
                  "Support and performance still vary by engine and game.",
        "what_h": "What Arara is",
        "what": ["Arara brings several emulators together in one Xbox app: one library for every system, the same "
                 "menus everywhere, a web portal to send games from a phone or computer, and a player profile with "
                 "achievements and play time.",
                 "Each emulator is the work of its own project (Eden, XBSX2, Xenia Canary, SpartanPort and the libretro "
                 "cores). Arara adapts them to the Xbox and adds the shared library, the portal, the profile and the "
                 "interface."],
        "platforms_h": "Systems",
        "platforms": [
            ("Nintendo Switch", "Eden, through Jadyx's Direct3D 12 Xbox port", "Playable foundation; compatibility varies by game. Updates, DLC, mods and cheats in the app."),
            ("PlayStation 2", "XBSX2, the Xbox version of PCSX2", "Games run on the console, with memory cards and per-game settings."),
            ("Xbox 360", "Xenia Canary", "Integrated, with title updates and DLC; gameplay inside Arara not yet confirmed on console."),
            ("God of War III Remastered", "SpartanPort (gow3_xbox)", "Runs on the console from your own copy, also from a USB drive."),
            ("Classic consoles", "libretro cores loaded by Arara", "NES, SNES, Mega Drive, Master System, Game Gear, Game Boy, Game Boy Color, Game Boy Advance, PlayStation, Dreamcast, PSP, GameCube, Wii, PC Engine and CD, Sega Saturn, Nintendo DS and Nintendo 64. PlayStation runs on an Xbox Series S; the others are not yet tested on console."),
        ],
        "features_h": "What you get",
        "features": [
            ("One library", "covers, favorites, search, one platform at a time or a section for each, and box art found by the file's name."),
            ("Arara Portal", "a page on your phone or computer, on the same network, to send games, updates, saves, BIOS files and covers."),
            ("Built for a TV", "controller-first menus, text sized for a TV, and a three-step first-use assistant."),
            ("Classic extras", "save states with pictures, rewind, fast-forward, cheats, CRT and LCD pictures, up to four players and disc swapping."),
            ("RetroAchievements", "with your own free account, softcore or hardcore, shown over the game and kept in your profile."),
            ("Network play", "PSP ad hoc and online, Dreamcast online through DCNet, GameCube with the Broadband Adapter or XLink Kai."),
            ("Games on a USB drive", "play without filling the console's storage, with a copy of the saves on the drive."),
            ("Three languages", "Portuguese (Brazil), English and Spanish, following the console by default."),
        ],
        "look_h": "A look inside",
        "look_note": "Illustrations drawn from the interface code, not photos of a console.",
        "alts": ["Arara: one library, multiple systems, for Xbox Series X|S in Developer Mode",
                 "Every platform in Arara, with its engine and status",
                 "Settings, Emulators: every engine and classic console",
                 "A classic console's page: buttons, BIOS and emulator options",
                 "A classic console's buttons: which Xbox button plays each one"],
        "start_h": "Getting started",
        "start": ["Turn on Developer Mode on an Xbox Series X or Series S and open Dev Home.",
                  "Download a signed Arara package from the Releases page.",
                  "From a computer on the same network, open the Xbox Device Portal at the address Dev Home shows, and install the package with its dependencies.",
                  "Set the app type to Game in Dev Home, then open Arara.",
                  "Add your own legally obtained games, and any BIOS, firmware or keys a system needs, through the Arara Portal or a USB drive."],
        "faq_h": "Questions",
        "faq": [
            ("Is Arara free?", "Yes. Arara is open source under the GPL-3.0 license, and so is its code on GitHub."),
            ("Does it come with games, BIOS files or keys?", "No. You use your own legally obtained games and the files each system needs."),
            ("Does it need a modded console?", "No. It runs in the Xbox's official Developer Mode, which needs a Microsoft developer account."),
            ("Which consoles does it run on?", "Xbox Series X and Xbox Series S. Most testing so far is on a Series S."),
            ("Is Arara made by Microsoft, Nintendo or Sony?", "No. It is an independent project, not affiliated with or endorsed by any of them."),
        ],
        "credits": "The emulation is the work of the projects Arara builds on: see the full credits on GitHub.",
        "credits_link": "full credits",
        "legal": "Xbox, Nintendo Switch, PlayStation and the other names on this page are trademarks of their owners. "
                 "Arara is not affiliated with or endorsed by them.",
        "updated": "Updated",
    },
    "pt": {
        "lang": "pt-BR", "path": "pt-br/", "other": "", "other_label": "English",
        "title": "Arara para Xbox: Switch, PS2, Xbox 360 e consoles clássicos no Xbox Series X|S (Dev Mode)",
        "description": "Arara é um hub de emulação gratuito e de código aberto para Xbox Series X|S no Modo Desenvolvedor: "
                       "Nintendo Switch, PlayStation 2, Xbox 360, God of War III e consoles clássicos numa biblioteca só.",
        "tagline": "Uma biblioteca. Vários sistemas.",
        "lead": "Um hub de jogos e emulação gratuito e de código aberto para Xbox Series X e Series S no Modo "
                "Desenvolvedor, feito para controle e TV.",
        "download": "Baixar a versão mais recente", "source": "Código no GitHub", "roadmap": "Roadmap",
        "status": f"Versões de teste: o Arara {LATEST} é o pacote mais recente, feito para testar num Xbox Series S. "
                  "O suporte e o desempenho ainda variam por emulador e por jogo.",
        "what_h": "O que é o Arara",
        "what": ["O Arara junta vários emuladores num app só para o Xbox: uma biblioteca para todos os sistemas, os mesmos "
                 "menus em todos, um portal na web para mandar jogos pelo celular ou computador e um perfil com "
                 "conquistas e tempo de jogo.",
                 "Cada emulador é trabalho do seu próprio projeto (Eden, XBSX2, Xenia Canary, SpartanPort e os núcleos "
                 "libretro). O Arara adapta todos ao Xbox e acrescenta a biblioteca, o portal, o perfil e a interface."],
        "platforms_h": "Sistemas",
        "platforms": [
            ("Nintendo Switch", "Eden, pelo porte Direct3D 12 do Jadyx para Xbox", "Base jogável; a compatibilidade varia por jogo. Atualizações, DLC, mods e cheats no app."),
            ("PlayStation 2", "XBSX2, a versão para Xbox do PCSX2", "Os jogos rodam no console, com cartões de memória e ajustes por jogo."),
            ("Xbox 360", "Xenia Canary", "Integrado, com atualizações e DLC; jogar dentro do Arara ainda não foi confirmado no console."),
            ("God of War III Remastered", "SpartanPort (gow3_xbox)", "Roda no console a partir da sua própria cópia, também de um pendrive."),
            ("Consoles clássicos", "núcleos libretro carregados pelo Arara", "NES, SNES, Mega Drive, Master System, Game Gear, Game Boy, Game Boy Color, Game Boy Advance, PlayStation, Dreamcast, PSP, GameCube, Wii, PC Engine e CD, Sega Saturn, Nintendo DS e Nintendo 64. O PlayStation roda num Xbox Series S; os outros ainda não foram testados no console."),
        ],
        "features_h": "O que vem junto",
        "features": [
            ("Uma biblioteca", "capas, favoritos, busca, uma plataforma por vez ou uma seção para cada, e capas encontradas pelo nome do arquivo."),
            ("Portal Arara", "uma página no celular ou no computador, na mesma rede, para mandar jogos, atualizações, saves, BIOS e capas."),
            ("Feito para TV", "menus pensados para o controle, texto no tamanho da TV e um assistente de primeiro uso em três passos."),
            ("Extras nos clássicos", "save states com imagem, voltar no tempo, acelerar, cheats, imagens de CRT e LCD, até quatro jogadores e troca de disco."),
            ("RetroAchievements", "com a sua própria conta gratuita, softcore ou hardcore, mostradas sobre o jogo e guardadas no perfil."),
            ("Jogo em rede", "PSP ad hoc e online, Dreamcast online pelo DCNet, GameCube com o adaptador de rede ou XLink Kai."),
            ("Jogos no pendrive", "jogue sem encher o armazenamento do console, com uma cópia dos saves no próprio pendrive."),
            ("Três idiomas", "português (Brasil), inglês e espanhol, seguindo o console por padrão."),
        ],
        "look_h": "Por dentro",
        "look_note": "Ilustrações desenhadas a partir do código da interface, não fotos de um console.",
        "alts": ["Arara: uma biblioteca, vários sistemas, para Xbox Series X|S no Modo Desenvolvedor",
                 "Todas as plataformas do Arara, com o emulador e a situação de cada uma",
                 "Configurações, Emuladores: todos os emuladores e consoles clássicos",
                 "A página de um console clássico: botões, BIOS e opções do emulador",
                 "Os botões de um console clássico: qual botão do Xbox faz cada um"],
        "start_h": "Como começar",
        "start": ["Ative o Modo Desenvolvedor num Xbox Series X ou Series S e abra o Dev Home.",
                  "Baixe um pacote assinado do Arara na página de versões (Releases).",
                  "Num computador na mesma rede, abra o Xbox Device Portal no endereço que o Dev Home mostra e instale o pacote com as dependências.",
                  "No Dev Home, marque o tipo do app como Game e abra o Arara.",
                  "Adicione seus próprios jogos, obtidos de forma legal, e a BIOS, o firmware ou as chaves que cada sistema pede, pelo Portal Arara ou por um pendrive."],
        "faq_h": "Perguntas",
        "faq": [
            ("O Arara é gratuito?", "Sim. O Arara é de código aberto, sob a licença GPL-3.0, com o código no GitHub."),
            ("Vem com jogos, BIOS ou chaves?", "Não. Você usa seus próprios jogos, obtidos de forma legal, e os arquivos que cada sistema pede."),
            ("Precisa de console desbloqueado?", "Não. Ele roda no Modo Desenvolvedor oficial do Xbox, que pede uma conta de desenvolvedor da Microsoft."),
            ("Em quais consoles ele roda?", "Xbox Series X e Xbox Series S. Os testes até agora foram feitos num Series S."),
            ("O Arara é da Microsoft, da Nintendo ou da Sony?", "Não. É um projeto independente, sem ligação com nenhuma delas e sem o apoio delas."),
        ],
        "credits": "A emulação é trabalho dos projetos em que o Arara se apoia: veja os créditos completos no GitHub.",
        "credits_link": "créditos completos",
        "legal": "Xbox, Nintendo Switch, PlayStation e os outros nomes desta página são marcas dos seus donos. "
                 "O Arara não tem ligação com eles nem o apoio deles.",
        "updated": "Atualizado em",
    },
}

CSS = """
:root{--bg:#0d1411;--panel:#16211c;--line:#26372f;--text:#eef4f0;--muted:#a8bbb1;--accent:#3ddc84;--accent2:#ffb02e}
*{box-sizing:border-box}html{scroll-behavior:smooth}
body{margin:0;background:var(--bg);color:var(--text);font:17px/1.6 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
a{color:var(--accent)}a:focus-visible,.button:focus-visible{outline:3px solid var(--accent2);outline-offset:3px}
header,main,footer{max-width:1040px;margin:0 auto;padding:0 20px}
nav{display:flex;justify-content:space-between;align-items:center;padding:16px 0}
nav strong{font-size:20px;letter-spacing:.5px}
.hero{text-align:center;padding:12px 0 8px}.hero img{width:100%;max-width:860px;height:auto;border-radius:14px;border:1px solid var(--line)}
h1{font-size:clamp(30px,5vw,46px);line-height:1.15;margin:22px 0 6px}
.tagline{font-size:22px;color:var(--accent2);margin:0}.lead{color:var(--muted);max-width:720px;margin:10px auto 22px}
.buttons{display:flex;flex-wrap:wrap;gap:12px;justify-content:center}
.button{display:inline-block;padding:12px 20px;border-radius:10px;text-decoration:none;font-weight:600;border:1px solid var(--line);color:var(--text);background:var(--panel)}
.button.primary{background:var(--accent);color:#06210f;border-color:var(--accent)}
.status{margin:26px auto 0;max-width:760px;padding:12px 16px;border-left:4px solid var(--accent2);background:var(--panel);border-radius:8px;color:var(--muted);font-size:15px}
section{padding:26px 0;border-bottom:1px solid var(--line)}h2{font-size:28px;margin:0 0 14px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(240px,1fr));gap:14px}
.card{background:var(--panel);border:1px solid var(--line);border-radius:12px;padding:16px}
.card h3{margin:0 0 4px;font-size:18px}.card .engine{color:var(--accent);font-size:14px;margin:0 0 6px}.card p{margin:0;color:var(--muted);font-size:15px}
.shots{display:grid;grid-template-columns:repeat(auto-fit,minmax(300px,1fr));gap:14px}
figure{margin:0}figure img{width:100%;height:auto;border-radius:10px;border:1px solid var(--line)}
figcaption,.note{color:var(--muted);font-size:14px}
ol li{margin:6px 0}details{background:var(--panel);border:1px solid var(--line);border-radius:10px;padding:12px 16px;margin:10px 0}
summary{cursor:pointer;font-weight:600}details p{margin:8px 0 0;color:var(--muted)}
footer{padding:24px 20px 40px;color:var(--muted);font-size:14px}
"""

def e(text):
    return html.escape(text, quote=True)

def page(t):
    url = BASE + t["path"]
    up = "../" if t["path"] else ""
    pic = lambda name: f"{up}assets/{name}"
    data = [{
        "@context": "https://schema.org", "@type": "SoftwareApplication", "name": "Arara",
        "alternateName": ["Arara for Xbox", "Arara Xbox emulator"], "url": url, "description": t["description"],
        "applicationCategory": "GameApplication", "operatingSystem": "Xbox Series X|S (Developer Mode)",
        "softwareVersion": LATEST, "license": "https://www.gnu.org/licenses/gpl-3.0.html",
        "codeRepository": REPO, "downloadUrl": RELEASES, "image": BASE + "assets/arara-card.png",
        "isAccessibleForFree": True, "offers": {"@type": "Offer", "price": "0", "priceCurrency": "USD"},
        "inLanguage": ["pt-BR", "en", "es"], "dateModified": UPDATED,
    }, {
        "@context": "https://schema.org", "@type": "FAQPage",
        "mainEntity": [{"@type": "Question", "name": q, "acceptedAnswer": {"@type": "Answer", "text": a}} for q, a in t["faq"]],
    }]
    platforms = "\n".join(
        f'<div class="card"><h3>{e(n)}</h3><p class="engine">{e(eng)}</p><p>{e(s)}</p></div>' for n, eng, s in t["platforms"])
    features = "\n".join(f'<div class="card"><h3>{e(n)}</h3><p>{e(d)}</p></div>' for n, d in t["features"])
    shots = "\n".join(
        f'<figure><img src="{pic(name)}" alt="{e(alt)}" width="1280" height="{640 if name == "platforms.png" else 720}" loading="lazy"></figure>'
        for name, alt in list(zip(PICTURES, t["alts"]))[1:])
    steps = "\n".join(f"<li>{e(s)}</li>" for s in t["start"])
    faq = "\n".join(f"<details><summary>{e(q)}</summary><p>{e(a)}</p></details>" for q, a in t["faq"])
    what = "\n".join(f"<p>{e(p)}</p>" for p in t["what"])
    credits = e(t["credits"]).replace(e(t["credits_link"]), f'<a href="{CREDITS}">{e(t["credits_link"])}</a>', 1)
    return f"""<!DOCTYPE html>
<html lang="{t['lang']}">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{e(t['title'])}</title>
<meta name="description" content="{e(t['description'])}">
<link rel="canonical" href="{url}">
<link rel="alternate" hreflang="en" href="{BASE}">
<link rel="alternate" hreflang="pt-BR" href="{BASE}pt-br/">
<link rel="alternate" hreflang="x-default" href="{BASE}">
<meta property="og:type" content="website">
<meta property="og:title" content="{e(t['title'])}">
<meta property="og:description" content="{e(t['description'])}">
<meta property="og:url" content="{url}">
<meta property="og:image" content="{BASE}assets/arara-card.png">
<meta name="twitter:card" content="summary_large_image">
<link rel="icon" href="{pic('arara-card.png')}">
<style>{CSS}</style>
<script type="application/ld+json">{json.dumps(data, ensure_ascii=False)}</script>
</head>
<body>
<header><nav><strong>Arara</strong><a href="{up}{t['other']}" hreflang="{'pt-BR' if t['lang'] == 'en' else 'en'}">{e(t['other_label'])}</a></nav>
<div class="hero">
<img src="{pic('arara-card.png')}" alt="{e(t['alts'][0])}" width="1280" height="720">
<h1>{e(t['title'].split(':')[0])}</h1>
<p class="tagline">{e(t['tagline'])}</p>
<p class="lead">{e(t['lead'])}</p>
<div class="buttons"><a class="button primary" href="{RELEASES}/latest">{e(t['download'])}</a><a class="button" href="{HUB}">{e(t['source'])}</a><a class="button" href="{ROADMAP}">{e(t['roadmap'])}</a></div>
<p class="status">{e(t['status'])}</p>
</div></header>
<main>
<section id="about"><h2>{e(t['what_h'])}</h2>{what}</section>
<section id="systems"><h2>{e(t['platforms_h'])}</h2><div class="grid">{platforms}</div></section>
<section id="features"><h2>{e(t['features_h'])}</h2><div class="grid">{features}</div></section>
<section id="look"><h2>{e(t['look_h'])}</h2><div class="shots">{shots}</div><p class="note">{e(t['look_note'])}</p></section>
<section id="start"><h2>{e(t['start_h'])}</h2><ol>{steps}</ol></section>
<section id="faq"><h2>{e(t['faq_h'])}</h2>{faq}</section>
</main>
<footer><p>{credits}</p><p>{e(t['legal'])}</p><p>{e(t['updated'])} {UPDATED} · <a href="{REPO}">github.com/uaibrain-lab/Arara</a> · GPL-3.0</p></footer>
</body>
</html>
"""

def llms(t):
    lines = [f"# Arara", "", f"> {t['description']}", "", *t["what"], "",
             "## Systems", *[f"- {n} ({eng}): {s}" for n, eng, s in t["platforms"]], "",
             "## Features", *[f"- {n}: {d}" for n, d in t["features"]], "",
             "## Links", f"- [Source code]({HUB})", f"- [Releases]({RELEASES})", f"- [Roadmap]({ROADMAP})",
             f"- [Page in Portuguese]({BASE}pt-br/)", "",
             "## Questions", *[f"- {q} {a}" for q, a in t["faq"]], ""]
    return "\n".join(lines)

def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else "site-out")
    root = Path(__file__).resolve().parents[3]
    (out / "assets").mkdir(parents=True, exist_ok=True)
    (out / "pt-br").mkdir(exist_ok=True)
    for name in PICTURES:
        shutil.copyfile(root / "docs/assets/readme" / name, out / "assets" / name)
    for t in TEXT.values():
        (out / t["path"] / "index.html").write_text(page(t), encoding="utf-8")
    (out / ".nojekyll").write_text("", encoding="utf-8")
    (out / "robots.txt").write_text(f"User-agent: *\nAllow: /\nSitemap: {BASE}sitemap.xml\n", encoding="utf-8")
    (out / "sitemap.xml").write_text(
        '<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n'
        + "".join(f"  <url><loc>{BASE}{p}</loc><lastmod>{UPDATED}</lastmod></url>\n" for p in ("", "pt-br/"))
        + "</urlset>\n", encoding="utf-8")
    (out / "llms.txt").write_text(llms(TEXT["en"]), encoding="utf-8")

if __name__ == "__main__":
    main()
