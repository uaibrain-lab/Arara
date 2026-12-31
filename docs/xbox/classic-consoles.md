# Consoles clássicos no Arara

Os consoles clássicos rodam por núcleos libretro que vêm dentro do pacote do Arara. O Arara carrega o
núcleo como uma biblioteca e faz o resto ele mesmo: desenha a imagem (Direct2D sobre uma swapchain
D3D11), toca o som (XAudio2 a 48 kHz), lê os controles e mostra o mesmo menu Menu + View dos outros
motores. Nenhum programa ou janela do RetroArch é aberto.

## Onde está o código

| Parte | Arquivo |
| --- | --- |
| Consoles, extensões, núcleo de cada um, BIOS | `src/jadyx/classic/classic_systems.h` |
| Anfitrião libretro (ambiente, imagem, som, controle, battery save, estados, opções) | `src/jadyx/classic/classic_core.*` |
| Som levado a 48 kHz com ritmo ajustado pela fila | `src/jadyx/classic/classic_audio.h` |
| Estados com imagem (slot 0 ao sair, 1 a 10 do jogador) | `src/jadyx/classic/classic_states.h` |
| Menu (páginas, cursor, confirmações) | `src/jadyx/classic/classic_menu.h` |
| Sessão no console (janela, tela, som, controles, retomada) | `src/jadyx/app/native_classic.*` |
| BIOS pelo Portal ou pendrive | `src/jadyx/classic/classic_bios.h` |
| Núcleos pinados, receita e compilação UWP | `tools/xbox/classic-cores.txt`, `tools/xbox/classic/`, `tools/xbox/build-classic-cores.ps1` |
| Teste no PC (núcleo de teste e núcleos reais) | `tools/xbox/tests/classic-core.cpp` |

## Licenças

O Arara é GPL-3.0. Só entram núcleos com licença compatível:

| Console | Núcleo | Licença | Estado |
| --- | --- | --- | --- |
| NES | Mesen | GPL-3.0 | No pacote (CI) |
| Game Boy, Color, Advance | mGBA | MPL-2.0 | No pacote (CI) |
| SNES | bsnes | GPL-3.0 | No pacote (CI): compilado com o clang-cl do Visual Studio; o patch (`patches/bsnes.patch`) troca o que a biblioteca nall usa do Windows de desktop (arquivos, mapeamento, pastas do sistema, números aleatórios, relógio) pelas chamadas de app, e o libco usa as fibras `Ex` |
| Mega Drive | clownmdemu | AGPL-3.0 | No pacote (CI) |
| Master System, Game Gear | Gearsystem | GPL-3.0 | No pacote (CI) |
| PlayStation | SwanStation | GPL-3.0 | No pacote (CI): imagem pela placa de vídeo (Direct3D 11, o renderizador da libretro dele, com resolução interna 4x de início), recompilador ligado; o patch (`patches/swanstation.patch`) troca a memória do recompilador e da RAM pelas chamadas FromApp e desliga os espelhos do fastmem, que pedem endereços fixos; pede a BIOS |
| Dreamcast | parallel-dc (Flycast da libretro) | GPL-2.0 ou posterior | No pacote (CI): compilado com o clang-cl, só com o renderizador Direct3D 11, que desenha na placa de vídeo que o Arara entrega ao núcleo; BIOS própria (HLE). `flycast/uwp.h` troca as chamadas de memória (recompilador, fastmem) pelas FromApp; o patch tira o que só existe com OpenGL. Ainda importa algumas funções do kernel32 pelo nome (arquivos, threads), a confirmar no console |
| PSP | PPSSPP | GPL-2.0 ou posterior | No pacote (CI): o Makefile da libretro do próprio PPSSPP, que tem versão UWP, só com Direct3D 11 (o patch tira OpenGL, UPnP e o que o app UWP dele faz pela Windows Runtime). Os arquivos dele (fontes, shaders) vão junto no pacote, e a pasta de sistema do núcleo é a do pacote. Jogos: .cso, e .iso ou .pbp numa pasta psp (ou com nome .psp.iso) |
| GameCube, Wii | Dolphin (núcleo da libretro) | GPL-2.0 ou posterior | No pacote (CI): o CMake do próprio Dolphin, compilado como para o desktop e ligado só com o WindowsApp.lib, para o que um app não pode chamar aparecer na ligação; o patch tira HTTP (curl), QoS, Wiimote de verdade pela árvore de dispositivos, a tabela de rotas e as pastas conhecidas, e o imgui sem área de transferência. A memória do JIT e o fastmem já usam as chamadas FromApp. A pasta Sys vai junto no pacote. Jogos: .rvz, .gcz, .gcm, .wbfs, .wia, .ciso, e .iso numa pasta gamecube, gc ou wii (ou com nome .gc.iso / .wii.iso) |

Genesis Plus GX, PicoDrive e Snes9x proíbem uso comercial e não podem ser juntados a GPL.

## Comportamento

- **Jogos:** reconhecidos pela extensão. Um `.chd` é de PlayStation quando está numa pasta `ps1`, `psx`
  ou `PlayStation`, ou se chama `<jogo>.ps1.chd`; fora disso continua sendo do PS2.
- **Saves do jogo:** `LocalState/classic/saves/<console>/<jogo>.srm`, gravados a cada 5 s se mudaram, ao
  abrir o menu, ao ir para a tela inicial do console e ao sair. Copiados para o pendrive como os do PS2.
- **Estados:** `LocalState/classic/games/<console>/<jogo>/state-<n>.bin` com a imagem `state-<n>.pic`.
- **Retomada:** "Salvar estado e sair", ir para a tela inicial do console ou fechar o app guardam o slot 0
  e a marca `resume`; a próxima abertura volta a esse ponto. "Sair sem salvar estado" tira a marca.
- **Imagem:** Pixels nítidos, Suave, Linhas de TV (CRT), TV antiga (CRT, curva), Tela de portátil (LCD) e
  Tela inteira, no menu do jogo. As linhas de TV seguem as linhas do próprio console (cerca de 240), também
  quando a placa de vídeo desenha em resolução maior; a TV antiga soma a elas as bordas mais escuras de um
  tubo curvo; a tela de portátil desenha pixels nítidos com a grade fina entre eles, uma célula para cada
  pixel do console (a tela dupla do DS conta como 256x384). Tudo no Direct2D do apresentador, sem shader
  (`classic_picture.h`).
- **Nintendo 64** (27/12): ParaLLEl-N64 sem OpenGL. O angrylion desenha a imagem na CPU e o interpretador
  com cache roda o jogo (`.z64`, `.n64`, `.v64`). Os renderizadores e o RSP que pedem OpenGL ou Vulkan ficam
  escondidos nas opções. A velocidade ainda precisa ser medida no Series S.
  - O recompilador x64 do núcleo (Ari64) também vem no pacote, em Sistema > Processador; o Arara começa no
    interpretador até ele ser testado no console. Um app UWP não pode ter páginas graváveis e executáveis ao
    mesmo tempo, então o cache de código fica numa memória própria perto do núcleo (o código gerado alcança o
    núcleo por endereços relativos de 2 GB) e cada página é gravável ou executável: uma falha de acesso nela
    troca o modo. Sem a capacidade codeGeneration ou sem memória ao alcance, o jogo roda no interpretador.
    Os deslocamentos de struct que o assembly usa são gerados de novo com o MSVC antes do build.
- **Discos em vários arquivos pelo Portal** (27/12): em Jogos em pasta, a pasta com o .cue, .gdi, .m3u ou
  .ccd e as faixas (.bin, .img, .sub, .iso, .raw, .wav) vai para `<console>/<jogo>/` na pasta de jogos
  (`ps1`, `dreamcast`, `saturn` ou `pcecd`), onde a biblioteca já sabe o console. O .gdi é do Dreamcast; para
  um .cue, o nome de uma pasta acima diz o console ou o jogador escolhe (PlayStation primeiro). Cada lista é
  lida assim que chega inteira, e um arquivo que ela cita e não veio recusa o envio (`dump_disc`), antes das
  faixas. O envio continua de onde parou, como o do God of War III (`dump_upload.cpp`).
  Jogo de vários discos enviado sem .m3u (só os .cue ou .ccd de cada disco): o Portal escreve um
  `<jogo>.m3u` com os discos em ordem ("Disc 2" antes de "Disc 10"), para trocar de disco pelo menu.
  Um .m3u pode listar discos em .chd, e o .sbi do LibCrypt (PlayStation europeu) vai junto quando tem o
  nome de um disco. Na biblioteca, um jogo com .m3u é uma entrada só: os discos que ele cita, na mesma
  pasta, não aparecem como jogos à parte (`DropPlaylistDiscs`, também no pendrive).
  O Portal também apaga um disco assim, a pasta inteira, quando ela é só dele: as listas e os arquivos que
  elas citam, sem outra pasta dentro (`ClassicDiscFolder`); um .cue que divide a pasta com outros jogos fica.
- **GameCube em rede** (27/12): o adaptador da porta serial 1 do Dolphin (`dolphin_gc_sp1`) vai para o grupo
  Jogo em rede. Ficam só Nenhum, Embutido (a rede do próprio Dolphin, que leva jogos como Phantasy Star Online
  aos servidores mantidos pela comunidade) e XLink (jogos de rede local pelo XLink Kai num computador). Os
  que pedem um driver de rede ou programa do computador (TAP, tapserver, IPC) e a placa de arcade saem da
  lista (`Guide::HiddenValues`). Sem teste no Xbox.
- **Voltar no tempo no Nintendo DS** (27/12): os momentos de voltar no tempo guardam o mais novo inteiro e os
  mais velhos só com o que mudou para o seguinte (`classic_rewind.h`). Os 6,5 MB de cada estado do melonDS
  cabem assim nos mesmos 48 MB, e o DS ganhou o voltar no tempo (LT por padrão).
- **Saída do PlayStation** (27/12): ao fechar, o SwanStation trocava o Direct3D 11 por um renderizador de
  software (lendo a imagem de volta e abrindo a thread dele) só para fechar o jogo logo depois. No UWP ele
  agora fecha o sistema direto no Direct3D 11. É o passo pesado que vinha antes do travamento em "Salvar e
  sair"; sem teste no Xbox ainda, e o vigia de 20 s por passo continua valendo.
- **Jogo em rede entre dois consoles** (30/12): nos clássicos que não têm rede própria (todos menos PSP,
  Dreamcast e GameCube), a opção do Arara `arara_netplay` no grupo Jogo em rede: Desligado, Hospedar (jogador 1)
  ou Entrar (jogador 2). Os dois consoles abrem o mesmo jogo na mesma rede; quem entra procura o anfitrião sozinho
  (UDP 55435, broadcast) e o anfitrião manda o estado dele, então os dois começam do mesmo momento. Cada lado manda
  os botões do quadro 3 à frente e o jogo só anda quando os dois chegaram (lockstep, `classic_netplay.h`); a cada
  300 quadros os dois comparam o checksum do estado, e se diferir o anfitrião manda o estado de novo. O jogo recusa
  quem tem outra cópia, outra versão do emulador ou outras opções do emulador. Voltar no tempo e acelerar ficam
  desligados, e o hardcore do RetroAchievements deixa o jogo em rede de fora. Teste: `classic-netplay.cpp` (perda,
  repetição e troca de ordem dos pacotes, ressincronia, recusas, sockets). Sem teste no Xbox.
- **Jogo em rede pela internet** (31/12): quando o console está numa sala online (aba Online, as salas de
  multijogador do Eden, as mesmas do Switch), o jogo em rede vai pela sala (`classic_netplay_room.cpp`): os pacotes
  viajam como pacotes de proxy UDP da sala, de membro a membro, e ninguém precisa abrir porta no roteador. Quem
  entra pergunta a todos da sala até o anfitrião responder. O atraso dos botões sai do tempo até a sala (ida e
  volta e variação, em quadros, mais 2; de 3 a 15), e cada lado usa o seu. Sem sala, continua a rede do console.
  Sem teste no Xbox.
- **Jogo em rede** (27/12): o grupo Jogo em rede das opções mostra o ad hoc do PPSSPP (ligar, servidor
  público ou endereço IP, ser o servidor, canal). O endereço IP vai dígito por dígito, como o PPSSPP pede.
  O MAC de cada console o próprio PPSSPP sorteia. No Dreamcast, o Flycast vem com ENABLE_MODEM: o grupo
  escolhe o modem ou o Broadband Adapter na porta de expansão e liga o DCNet, o relay que leva os jogos
  online aos servidores que ainda funcionam.
- **Controles:** Configurações > Controles abre os botões de cada console (GameCube e Wii à parte), os mesmos
  de Emuladores.
- **Perfil:** o tempo de jogo dos clássicos entra nas estatísticas e na retrospectiva do perfil.
- **Vigia da sessão:** se o jogo para de responder por 45 s, ou a saída passa de 20 s num passo (salvar
  o estado, gravar o save, soltar a tela, fechar o emulador), o Arara reinicia na biblioteca com o aviso
  de jogo parado; o estado guardado antes continua valendo. O `jadyx_diag.txt` diz em que passo parou.
- **Imagem:** pixels nítidos (linhas inteiras quando cabem), suave ou tela inteira, por jogo.
- **Controle:** RetroPad no layout do Super Nintendo (A do Xbox = B). No GameCube, cada botão é o da
  mesma letra (A do Xbox = A do GameCube, como no Dolphin); o Wii segue o RetroPad. O analógico esquerdo
  também move o direcional só nos consoles sem analógico (não no PlayStation, Dreamcast, PSP e
  GameCube/Wii). L2/R2 são analógicos. Menu + View por 1 s abre o menu e nunca chega ao jogo.
- **Botões do jogador:** no menu do jogo, "Botões" lista os botões do console (com os nomes do console
  no PlayStation, PSP e GameCube) e o botão do Xbox em cada um; ← → troca, e "Voltar ao padrão"
  desfaz. Fica por console em `LocalState/classic/controls/<console>.txt` (o Wii em `gamecube-wii.txt`).
- **Grupos de opções** (`classic_option_guide.h`): as opções do emulador aparecem em Imagem, Som, Controles e
  Sistema (as que o Arara nomeia, traduzidas e com uma linha de explicação) e Avançadas (todas as outras, com os
  nomes do núcleo). Opções que não fazem nada no console (caminhos de BIOS, log, rede, fastmem, VR) não aparecem.
  Algumas começam com o valor do Arara: resolução interna 4x no PlayStation, 3x no PSP e 2x no Dreamcast, e o
  PGXP (3D sem tremer) ligado no PlayStation.
- **Analógico como direcional:** nos consoles sem analógico e no PlayStation (cujo primeiro controle não tinha), o
  analógico esquerdo também move o direcional; os jogos de DualShock continuam lendo o analógico.
- **Opções do emulador:** o menu do jogo lista os ajustes do próprio núcleo (menos os que escolhem a
  API gráfica ou o renderizador, que tirariam o jogo da tela do Arara); valem para todos os jogos do
  console, em `LocalState/classic/consoles/<console>.txt`. A linha "Resolução" é o atalho para a
  resolução interna do Dolphin, do PPSSPP e do Flycast.
- **Configurações > Emuladores:** a lista mostra cada console clássico com o seu núcleo. A página de um
  console tem os mesmos botões do menu do jogo (no GameCube/Wii, dois mapas), a BIOS do PlayStation
  (encontrada ou não, e "Importar BIOS" pelo Portal) e as opções do emulador. A biblioteca nunca abre um
  núcleo: o menu do jogo grava a lista de opções do núcleo em `consoles/<console>.options` (nome, valores
  e padrão; `classic_settings.h`) ao abrir um jogo, e a página lê esse arquivo. Antes do primeiro jogo do
  console, a página diz para abrir um jogo uma vez. As escolhas vão para o mesmo `consoles/<console>.txt`.
- **Troca de disco:** quando o núcleo dá a bandeja (SwanStation, Dolphin) e o jogo tem mais de um disco
  (.m3u, PBP de vários discos), a linha "Disco" troca: abre a bandeja, põe o disco e fecha.
- **Capas:** a box art do acervo do libretro (`github.com/libretro-thumbnails`, o mesmo do RetroArch e do
  RetroBat), achada pelo nome do arquivo (No-Intro/Redump, com etiquetas, artigos e pontuação
  desconsiderados, preferindo a região do arquivo e depois EUA, Mundo e Europa). A lista de capas de cada
  console fica guardada por uma semana; sem capa, vale a imagem de onde o jogo parou.
- **Pelo Portal:** uma ISO ou CHD sem console no nome pede a plataforma (PS2, Xbox 360, PSP, GameCube,
  Wii, PlayStation ou Dreamcast), que vai no nome do arquivo (`.psp.iso`, `.gc.iso`, `.wii.iso`,
  `.ps1.chd`, `.dc.chd`).
- **PlayStation em .bin:** um disco numa imagem crua só (setores de 2352 bytes) é um jogo quando se chama
  `<jogo>.ps1.bin` (ou `.psx.bin`), como o Portal o grava ao receber um `.bin`; o Portal confere o
  sincronismo, o volume ISO 9660 no setor 16 e o sistema "PLAYSTATION". Um `.bin` sem esse nome é a
  faixa de um `.cue` ao lado (que é o listado) ou o cartucho de outro console, e não aparece sozinho.
- **BIOS do PlayStation:** `scph5501.bin`, `scph5500.bin` ou `scph5502.bin`, 512 KiB, pelo Portal
  (tipo "PlayStation 1 BIOS") ou junto da BIOS do PS2 no pendrive.

## Arquivos que o núcleo abre sozinho

O PlayStation abre o CUE e as faixas por conta própria. O Arara dá aos núcleos a interface de arquivos
do libretro (versão 1, `classic_vfs.h`): no app UWP ela abre com `CreateFile2FromApp`, que alcança o
pendrive; a biblioteca de arquivos do próprio núcleo só alcança as pastas do app.

## O que falta provar

Nada disso foi testado no Xbox. No PC (Linux), o anfitrião rodou os núcleos reais Mesen, mGBA, Gearsystem,
clownmdemu e bsnes com ROMs de teste feitas para isso: quadros, estados e saves conferidos. O SwanStation
rodou pelo anfitrião com um disco em branco e a OpenBIOS que vem nele: a imagem caiu para software
sozinha, com som a 44,1 kHz e estado de 11 MB indo e voltando. Na CI, o app UWP compila com o motor e
os cinco núcleos do pacote (Mesen, mGBA, Gearsystem, clownmdemu e SwanStation) compilam para UWP x64.
