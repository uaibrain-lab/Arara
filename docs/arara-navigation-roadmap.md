# Arara — roadmap de navegação e perfil
Diretriz do usuário — 13/12/2026. Implementação pendente, salvo componentes existentes indicados abaixo. Complementa o G0 dos motores; não substitui correções de runtime, saves, Pulse, retorno ou segundo boot.

## P1 — Cabeçalho e navegação
- [x] Cabeçalho inicial em código: avatar circular de inicial + nome local no lado esquerdo, sem substituição por Nextendo. Foto real depende do Store. Substituir o bloco da marca à esquerda de DrawHeader por avatar circular + nome do perfil local ativo. A marca permanece na identidade visual, splash e demais superfícies pertinentes. Não usar identidade Nextendo em lugar do perfil Arara.
- [x] Menu flutuante ancorado ao perfil (no código: profile_navigation; 22/12 o tempo dos clássicos passou a entrar nas estatísticas): editar perfil, conquistas, estatísticas, retrospectiva total e trocar perfil. Exportar/importar perfil dentro de edição/gerenciamento, sem duplicar rotas. Uma fonte de verdade no Store de conquistas; avatar padrão ou foto enviada pelo portal já previstos.
- [x] Código: centralizar ícones vetoriais de Início, Biblioteca, Online e Configurações; preservar navegação LB/RB e clique/toque. Exibir rótulo do item em foco/ativo, acessibilidade e contraste, sem depender de ícones ambíguos. Manter relógio e controle/bateria à direita, sem sobreposição em PT-BR/EN/ES ou nomes longos.
- [x] Código inicial: foco de controle no cabeçalho por cima de Início, filtro da Biblioteca e categoria Geral; esquerda/direita, A, B, LB/RB e clique. Popover só expõe Editar perfil (editor legado funcional) até as outras rotas reais. Testar modal, foco, escala/idiomas e extensão às demais páginas. Adicionar foco real de controle ao cabeçalho e popover: abrir com A, D-pad navega, B fecha e devolve foco, selecionar executa rota; bloquear vazamento de input ao conteúdo atrás e fechamento inadvertido. Usar UiPainter, layout 1280x720 e hit targets reais, sem novo swapchain. Sem troca de perfil durante jogo ou trabalho de perfil incompatível.
- [x] Integrar os componentes já publicados da branch feature/arara-achievements-ui (avatares 9a465a1, portal af62dc6). Conferido em 26/12: o seletor de oito avatares e a foto recortada pelo Portal estão na central desde a reconciliação com ec65911b. O que o ramo fez depois para o Xbox 360 (tempo de jogo, conquistas e a conta do perfil, 1145873b a 2f80bbe1, 15/12) ficou para trás: a central faz o mesmo pelo próprio caminho (`xenia_play.*`, `native_xenia.h`, uma conta por perfil). Não trazer esses commits.

## P1 — Biblioteca: adicionar jogos
- [x] Existe DrawImportTile, com mesmo Tile dos jogos e ação própria LibraryHit::Import.
- [x] Código: reaproveitar tile + como atalho direto ao portal Arara, em vez de Settings > Files. Abrir/reusar StartPortal e a tela de conexão pareada, mostrar URL/código e orientação breve; retornar à biblioteca e ao foco do tile. Respeitar gates de loading, picker, transferência, storage worker e teardown. Se houver erro, manter alternativa de importação local na seção de arquivos; sem iniciar jogo ou mudar filtro inadvertidamente.
- [x] Código: exibir card com dimensões/estados de foco iguais às capas, texto Adicionar jogos e descrição neutra a todos os motores; remover rótulo NSP · XCI que sugere apenas Switch. Visível em biblioteca completa, inclusive vazia; filtros que não representam coleção completa não precisam misturar ação com resultados. Não duplicar tile.

- [ ] Validar em execução o card +, biblioteca vazia, retorno, importação e foco após rescan, falha de rede e restrições de storage. Código publicado; build e hardware ainda não validados.

## P1 — Configurações
- [x] Separar categorias Geral, Controles, Emuladores e Armazenamento/Arquivos (22/12: Controles reúne os botões do Switch, PS2 e clássicos, e o assistente; sem teste no Xbox); preservar páginas funcionais, portas e operações existentes. Geral = opções transversais; Emuladores = Nintendo Switch (Eden), PS2 (XBSX2), Xbox 360 (Xenia), God of War III (motor PS4 dedicado). Dentro de cada motor, abrir submenus reais já disponíveis, reutilizar controles/descrições, mostrar somente opções suportadas. Não fingir que uma opção ou um motor não validado funciona; separar defaults globais do motor e overrides por jogo; não alterar FPS limite ou preferências silenciosamente. Adaptadores de preferências existentes não são prova de integração em execução.
- [x] Código: remover a entrada do atualizador legado nas configurações gerais; identificar a página gráfica e o painel de firmware/chaves como exclusivos do Nintendo Switch enquanto os submenus reais são integrados. Não confundir opções Eden com globais dos demais motores. Validação integrada pendente.
- [x] Código inicial: categoria Emuladores com rotas reais para Eden, ajustes gráficos globais PS2 (seleção de opções usuais) e GoW III (mesmo graphics.cfg da página por jogo). Xenia: submenu de filtro, nitidez, recorte e dithering ligado ao ABI SetDisplay; limite de FPS inalterado. PS2: cinco submenus globais (gráficos, áudio, controles, sistema e salvamentos), 47 opções usuais, edição escalar sem descartar chaves desconhecidas. BIOS e arquivos dos memory cards 1/2 agora selecionáveis globalmente; atalhos de importação direto ao portal. Criação e backup global de memory cards reutilizam o ABI nativo existente, em worker exclusivo, com bloqueio de operações concorrentes. Exportação de memory cards em arquivo pelo portal pareado: enumeração restrita, download do original, handle somente leitura e exclusão de operações concorrentes. Cartões em pasta e opções avançadas ainda pendentes; testes integrados necessários. Validação integrada pendente.
- [x] Remover editor de nome redundante de System quando perfil universal estiver ligado; migrar valor existente sem perda e apontar para Editar perfil. Preservar conta emulada e saves existentes. Código: com perfis, a linha do nome em Geral mostra o perfil e abre Editar perfil (22/12); o primeiro perfil nasce com o nome que estava em Geral; desde 26/12 as salas online também usam o nome do perfil, como o cabeçalho. Sem teste no Xbox.

## Fora do escopo — atualização do aplicativo
Diretriz mais recente do usuário: cancelar o atualizador interno enquanto não for possível instalar integralmente pelo próprio app no Xbox. Não implementar feed GitHub, download assistido, novas telas ou integração de update com Device Portal. Preservar código legado desativado e recuperação de versões, sem expor a opção no menu. A importação de jogos, DLCs, updates de jogos e fotos pelo Portal Arara continua normalmente. Preservar dados nas atualizações manuais externas.

## Ordem de entrega
1. Integrar perfil universal e fluxo de dados/avatares; cabeçalho e popover reais.
2. Atalho + para portal com os gates atuais (pode ser implementado independentemente).
3. Configurações agrupadas, rotas reais por motor, reaproveitar páginas.
4. Testes de foco e rotas em todas as línguas, acessibilidade, controle-only, retorno, troca de perfil, importação, retorno ao jogo. Consolidar em candidato integrado; executar testes gratuitos somente quando úteis.

Responsabilidades: Integração central possui cabeçalho, navegação, biblioteca, configurações, portal e pacote; Conquistas possui Store, snapshot de perfil, imagens, páginas/ações de conquistas/perfil e dados de retrospectiva. Coordenar contratos e branches; evitar duplicação e alterações concorrentes. Não declarar conclusão com mock/UI isolada.

## Integração do perfil na branch central
- Código reconciliado com feature/arara-achievements-ui ec65911b88aa921b77b5c77614cbd3309ab1884d: Store local, snapshot de identidade, cinco rotas do popover, editor de nome, oito avatares, restauração e foto via portal. Portal preserva exportação PS2; avatar usa RGBA fixa e aprovação local. Configuração CMake opt-in com SQLite x64 UWP e core compatível com active_identity e ps2_worker. Não usar SQLite desktop. Nenhum APPX/build/teste no Xbox realizado.
- Pendente obrigatório: dependências UWP efetivas, revisão de compilação e gates de portal/perfil, testes de entrada/foco/idioma, mapeamento nativo estável Eden UUID e Xenia XUID e isolamento de saves/Pulse. Não afirmar que trocar perfil separa saves do motor antes de provar. O fallback sem Store continua usando identidade local antiga; nenhum usuário Nextendo substitui o perfil.

## Identidade Eden — apresentação por sessão
- ACC Get/GetBase e LoadImage/GetImageSize consultam a apresentação temporária do System para UUID exato, sem reescrever o perfil ou avatar nativos. Nome UTF-8 limitado a 31 bytes sem cortar caracteres; imagem JPEG 256x256 limitada a 128 KiB. O serviço ACC cria outro ProfileManager, portanto a consulta usa explicitamente o System. Não confundir foto com Mii.
- Boot usa snapshot do Store e verifica o UUID nativo selecionado; sem associação exata, não renomeia conta e desativa Pulse para essa sessão (com Store habilitado); mantém o lançamento legado e não altera saves. Pulse usa UUID selecionado em vez de índice zero. Adoção explícita, provisionamento de outras contas, seleção nativa efetiva e isolamento de saves continuam pendentes; não declarar identidade universal concluída.

## P1 — Revisão de controles e opções por jogo (14/12)
- [x] Código: mapeamento sequencial geral, Menu inicia, entrada atual e progresso, avanço após soltar a entrada, cancelamento por Menu+View restaura rascunho e salvamento final sem sair do editor. Captura consome ações de navegação; falha de gravação não fecha o editor.
- [x] Código: mapeamento nativo PS2 de 24 entradas por porta, global nos controles 1/2 e por jogo (portas 1–8). DualShock 2 separado do diagrama Switch, posições físicas Xbox sem swap do launcher. Rejeitar duplicatas, cancelar sem alterar o perfil e gravar atomicamente. Não confundir com suporte a qualquer HID/porta no motor.
- [x] Código: opções da biblioteca abrem cards por jogo/plataforma antes dos submenus; B volta à visão de opções no nível raiz. Retirar ID técnico da faixa de título.
- [ ] Gate: teste do assistente, validação UWP/Xbox Series S, B e X durante captura, cancelamento/tempo limite, persistência após reinício, herança de perfil por jogo, duas portas, foco das opções/gerenciadores e estética em TV. Não declarar conclusão visual ou de execução antes desse teste.

### First-use and platform parity
- First-use flow (22/12, three steps): welcome with a short description; a checklist of what is ready (Switch keys and firmware, PS2 BIOS, PS1 BIOS, the other consoles) with "Portal", "USB drive" (one folder, everything found at once) or "later"; then games by the Portal, a USB drive or later. Every step can be skipped; successful completion persists independently of emulator files. Reopen from Settings > Controls > Assistant.
- [x] Código (22/12): um .iso sem console no nome pergunta qual é (PS2, Xbox 360, PSP, GameCube, Wii) ao abrir e ao indicar uma pasta, e renomeia o arquivo no lugar (Jogo.iso → Jogo.ps2.iso). Sem teste no Xbox.
- Switch now has its own engine submenu (graphics, controls, system files); global settings summary shows library counts, not Switch firmware/key status. Legacy general system rows and global file manager still need deeper separation of platform-specific operations.

- Global files now show only game folders and portal/network actions; Switch keys, firmware, updates and DLC remain available under Nintendo Switch > System files. Back navigation retains platform context and setup may skip PS2 and Switch independently.

- General settings now contain only hub-level preferences; Switch System owns game language, region, emulated date, surround audio, mod filtering and Mii editor. Stable persisted settings keys retained; navigation and pointer mapping use one scoped row projection. Regression coverage checks complete disjoint row sets and wraparound.

## Pedidos do usuário — 16/12/2026

- [x] Código: o primeiro uso vale também no Portal (cartão "Primeiros passos": jogos, Switch, PS2 e God of War III; mostra o que já está no console, pode ser pulado e reaberto).
- [x] Código: ninguém precisa de computador para começar. O assistente do console aceita um pendrive para a BIOS do PS2, para chaves e firmware do Switch (uma pasta só) e para os jogos.
- [x] Código: Arquivos do sistema do Switch. As linhas convertiam a seleção duas vezes desde a união dos ramos: chaves abriam o portal e DLC fechava o app.
- [x] Código: revisão de uso e visual do Portal e do console, feita olhando as telas desenhadas pelo próprio código (Portal no navegador, em computador e celular; console pelo `uwp_library_canvas.cpp` real sob Wine). Falta ver no Xbox. Compilado e testado na CI: run 49794265575, commit cd6328c3.
  - Portal: Amiibo saiu das abas e fica em Sistema › Nintendo Switch, ao lado de Chaves e Firmware, que dizem se já estão instalados. Botão de enviar só acende com arquivo escolhido; "Apagar jogo" no fim da página; perfil dividido em Foto, Retrospectiva e Cópia de segurança; cabeçalho em duas linhas no celular.
  - Console: início sem jogos e bloco "Adicionar jogos" oferecem portal (A) ou pendrive (Menu); assistente com três opções, já em "Continuar" quando os arquivos estão lá; plataforma sob cada capa na biblioteca; letras menores aumentadas; cada emulador com sua própria explicação.
- [ ] Saves separados por perfil (adiado: decisão do usuário em 17/12, um só perfil por console por enquanto; perfis já criados continuam guardados). Cada perfil com conta própria do Switch, cartões de PS2 e saves do GoW III próprios; migrar os atuais para o primeiro perfil sem mover nem apagar o original.
- [x] Código: abertura animada com a logo (`ui/arara_intro.h`), desenhada das faces do próprio vetor. Começa igual à tela de abertura do sistema, dobra, abre, bate as asas e entra no Início; qualquer botão a encerra. Teste portátil compara as pontas com `AraraLockup.svg`.
- [x] Código (falta ver no Xbox): cópia dos saves no pendrive, para os jogos que rodam dele (`storage/drive_saves.*`, testado com o pendrive saindo em cada passo). Switch por jogo; PS2 com todos os memory cards juntos; GoW III com a pasta `savedata`. Sem opção de desligar; a pasta de perfil ainda é `todos`. Trazer o save do pendrive descarta a sessão Pulse do console, avisando antes. CI: run 49805311173, commit a5cb307a. Jogar direto do pendrive, com atualizações e DLC sem copiar, já existe para Switch, PS2 e GoW III. Regras da cópia:
  - O save interno continua sendo o que o jogo usa; o pendrive recebe uma cópia depois de o jogo fechar, nunca durante a gravação.
  - Uma pasta visível (`Arara/saves/<plataforma>/<jogo>/<perfil>`), com gerações completas: copiar, conferir, só então publicar. Pendrive retirado no meio deixa a geração anterior inteira.
  - Ao abrir um jogo cujo pendrive traz um save de outro console, ou depois de resetar o Xbox, perguntar: continuar do pendrive ou do console. Nunca escolher por data nem juntar. O que for trocado vira cópia.
  - Chaves, firmware e BIOS não vão para o pendrive.
  - A pasta de jogos precisa ser autorizada com escrita; sem isso, dizer que a cópia está desligada em vez de falhar calado.
- [x] Código (falta provar no Xbox): uma falha do God of War III reinicia o Arara na biblioteca, com aviso, em vez de fechar o app (`app/engine_recovery.*`). Se o console recusar o reinício, o app fecha e a próxima abertura explica. CI: run 49817778363, commit 5e0e4805. Detalhes em `docs/xbox/xbox_gow3_pulse_roadmap.md`.
- [x] Código (falta provar no Xbox): Xenia (Xbox 360) na central, com o motor fixado em `tools/xbox/xenia-source-revision.txt` e montado junto do app na CI. Aceita `.xex` e `.x360.iso`, do console ou do pendrive. A volta à biblioteca depois de uma falha vale para Xbox 360, PS2 e God of War III. CI: run 49849510180, commit c374ecfb. Pendências em `docs/xenia-integration-handoff.md`.
- [x] Código (falta provar no Xbox): Xbox 360 completo. Atualizações e DLC pelo portal ou pendrive, com conferência do pacote, lista e remoção sem tocar nos saves; jogos em pacote (Arcade e GOD); uma conta por perfil, com saves separados; conquistas e tempo de jogo locais; saves pelo portal e copiados para o pendrive. Build conjunto: run 49881498521.
- [x] Código (falta provar no Xbox): Xbox 360. DLC em duas partes (arquivo e pasta `.data`) instalado pelo pendrive; ajustes de imagem por jogo; capa e nome de ISO/XEX pelo título, no acervo x360db. Pulse não é possível enquanto o motor recusar save states embutido.
- [x] Código (falta provar no Xbox): pendrive preparado em outro Xbox. Uma autorização mostra os jogos e avisa que há saves; eles são achados mesmo que o outro console tenha autorizado só uma pasta de dentro.
- [x] Correções do teste da 0.4.7.0 no Xbox Series S (código e CI; falta confirmar no console). CI: run 50058078195, commit bd1aed0d, motores GoW III c583e640, PS2 caa13f50, Xenia ad868600.
  - God of War III: animação de carregamento, preparação opcional dos shaders, capa, log próprio da sessão.
  - Menu + View por 1 s em todos os motores, explicado antes do primeiro jogo.
  - PS2: reabrir um jogo fechava o app. O motor abortava na segunda sessão do mesmo processo (camadas de configuração e tratador de falhas de memória instalados duas vezes). Causa lida no código; o log de 17/12 mostra o app morrendo nesse ponto, duas vezes.
  - PS2: L3 + R3 não abre mais o menu antigo; mudanças no menu de pausa ficam salvas por jogo (menos as velocidades); padrão 1080p, 16:9 com patches widescreen e MTVU ligado.
  - PS2: save importado com o "." e ".." como o mymc grava; primeiro memory card criado na importação.
  - Portal: capas de PS2 e God of War III buscadas pelo próprio portal.
- [x] God of War III: sair fechava o Arara (código; falta confirmar no console). Log do console de 17/12: quatro saídas, todas paradas depois da etapa 6 da liberação. O `Presenter` reiniciava os command buffers antes de destruir o rasterizador, que ainda chama `Finish()`; no Dozen, fechar de novo a lista falha, e a verificação encerrava o processo. As etapas seguintes (filas, áudio, HLE) nunca rodaram no console; cada uma grava uma linha em `gow3_engine.txt`.
- [x] Asserções do motor de GoW III e do PS2 chegam à recuperação (`engine_recovery`) em vez de encerrar o processo em silêncio. Biblioteca que não abre depois de um jogo: tenta de novo e, se falhar, reinicia o app. Se o console aceita o reinício, só o console dirá.
- [x] PS2: segurar Menu + View voltava à tela de título em jogos como Budokai 3, que usam Start + Select como reinício próprio. O motor agora retém os dois até ambos serem soltos, como nos outros (código; falta confirmar no console).
- [x] PS2: controle 2 (código; falta confirmar no console). A porta 2 vinha desligada e, mesmo ligada, sem nenhum botão atribuído. Agora vem ligada com os botões padrão, e o assistente mapeia o controle que apertar primeiro, ligando a porta ao salvar.
- [x] PS2: mapear os controles 1 e 2 pelo menu dentro do jogo (Configurações), com efeito na hora e salvo para o jogo (código; falta confirmar no console).
- [x] PS2: estados salvos escolhidos em uma lista com foto, data e hora, tanto para salvar quanto para carregar, incluindo o estado salvo ao sair e a versão anterior de cada slot (código; falta confirmar no console).
- [x] PS2: "Salvar estado e sair" volta àquele estado na próxima abertura do jogo. Antes o estado era gravado em um arquivo à parte, fora dos slots, e só era usado com "Retomar última sessão" ligado, que vem desligado (código; falta confirmar no console).
- [ ] PS2: carregar um estado falhou no console em 17/12, com causa ainda não provada. Pode ter sido slot vazio, já que o estado da saída não aparecia neles. O menu agora mostra o motivo, e o log grava o comando antes e depois.
- [x] PS2: menu dentro do jogo com a mesma tela dos outros (`GameMenuSurface`): o Arara desenha e o motor só mostra a imagem. Avisos do motor com o cartão e a fonte do app (código; falta confirmar no console).
  - Build completo verde na execução 50117705440 (host, motores e etapa conjunta). Telas conferidas por renderização local, não no console.
- [x] PS2: controle que desliga e liga de novo. Com o menu aberto, qualquer botão do controle seguinte assume; no jogo, ele volta a ser o primeiro número livre (código; falta confirmar no console).
- [x] PS2: `patches.zip` não ia no pacote, daí o aviso em todo jogo e as opções de widescreen e sem entrelaçamento sem efeito. O build baixa o conjunto publicado pelo PCSX2 e falha se ele faltar.
- [ ] PS2: confirmar se as travadas somem com o MTVU ligado. Na primeira vez de cada efeito ainda há compilação de shader.
- [x] Pedidos de 17/12, rumo à primeira release (código e CI; falta ver no Xbox). CI: run 50133960031, commit 9df60bcb, motores GoW III f50cbdfd, PS2 9cb71a3d, Xenia 1dec2705.
  - PS2, travadas: três causas encontradas e tratadas (efeitos remontados a cada sessão porque o driver do console não os guarda; motor compilado sem AVX2; ritmo de 59,94 contra 60 Hz). A primeira aparição de um efeito nunca visto ainda pode travar. Só o console confirma.
  - PS2, estado automático: ao abrir o menu, ao perder o foco e a cada três minutos quando é barato; a sessão anterior fica guardada à parte.
  - Visual: controle com o botão aceso no mapeamento, uma linha de ajuda por opção gráfica, menu do PS2 que surge e some aos poucos, o mesmo cartão de aviso em todos os motores (canto superior direito, 380 de largura).
  - God of War III: entrada e saída no visual do Arara, com a imagem da própria cópia do jogador ao fundo da entrada.
  - Abertura: som novo, sintetizado no app, preparado fora da linha de desenho.

## Pedidos do usuário — 17/12 e 19/12/2026

- [x] Código (falta ver no Xbox): consoles clássicos dentro do Arara, por núcleos libretro carregados pelo próprio app, sem RetroArch nem janela de outro programa. Imagem, som, controle, saves do jogo, estados com imagem (10 slots e o de saída), retomada ao reabrir, menu Menu + View igual aos outros motores, imagem nítida/suave/tela inteira por jogo. Biblioteca, Portal (jogos e BIOS do PS1) e cópia dos saves no pendrive. Detalhes em `docs/xbox/classic-consoles.md`.
  - Primeiros núcleos: Mesen (NES) e mGBA (Game Boy, Color e Advance), compilados para UWP na CI a partir das revisões em `tools/xbox/classic-cores.txt`.
  - Rodou no PC com os núcleos reais e ROMs de teste; no console, ainda não.
- [x] Clássicos: bsnes (SNES), clownmdemu (Mega Drive), Gearsystem (Master System e Game Gear), SwanStation (PlayStation, com BIOS). PlayStation rodou num Xbox Series S em 21/12; os outros ainda não foram vistos no console.
- [x] Dreamcast (parallel-dc, o Flycast do libretro, GPL-2.0-or-later), desenhando na GPU do console (Direct3D 11). Sem teste no Xbox.
- [x] GameCube e Wii pelo Dolphin do libretro; PSP pelo PPSSPP, ambos na GPU. Sem teste no Xbox.
- [x] README: tabela da versão testada de cada port de um jogo só. God of War III: CUSA01715, Xbox Series S.

## Entregas de 20 a 24/12/2026 (código e CI; falta ver no Xbox)

Tudo abaixo está no ramo central, compilado e testado pela CI (última execução verde: 51679327935, commit 8bed3ed1). Nada foi visto no console depois da 0.5.0.2, salvo o PlayStation.

- [x] Clássicos: PC Engine (e CD) pelo Beetle PCE Fast, Sega Saturn pelo Beetle Saturn e Nintendo DS pelo melonDS (duas telas, toque no direcional direito). Saturn e PC Engine CD pedem BIOS e aceitam .cue e .chd.
- [x] Clássicos: até quatro jogadores (portas próprias no Dreamcast e no GameCube, adaptador de quatro do núcleo no SNES e afins, multitap do PlayStation como opção do emulador).
- [x] Clássicos: imagem Linhas de TV (CRT), cheats por .cht, avançar mais rápido a cada toque e voltar no tempo enquanto segura, troca de disco, resolução trocada com o jogo rodando.
- [x] RetroAchievements completo, com a conta do próprio jogador: entrar pelas Configurações > Emuladores ou pelo Portal, softcore por padrão, hardcore com placares, insígnias nos desbloqueios, lista de cada jogo no menu e no Portal, discos .chd reconhecidos.
- [x] Perfil: o tempo de jogo dos clássicos entra nas estatísticas e na retrospectiva.
- [x] Portal em duas abas (Jogos e Sistema), como desenhado em 22/12: cartão + primeiro, lápis e lixeira em cada jogo, console escolhido em cartões, lista do que cada emulador precisa, nome e capa escolhidos pelo lápis.
- [x] Configurações: categoria Controles (botões do Switch, PS2 e de cada clássico, e o assistente).
- [x] Assistente de primeiro uso em três passos; .iso sem console no nome pergunta qual é e renomeia.
- [x] Auditoria de UI/UX (24/12): letras maiores para TV, tamanho de texto do console respeitado, B no Início pergunta antes de sair, redefinir os gráficos pede dois toques, os 396 textos das telas nos catálogos de idioma (português do Brasil, inglês e espanhol).
- [x] CI: as telas da biblioteca desenhadas pelo próprio código em português, espanhol e inglês a cada mudança, como etapa obrigatória.

## Próximos passos (escolhas do usuário em 23/12 e 26/12)

- [x] Formato da hora com Automático, seguindo o console, além de 12 h e 24 h (26/12; quem tinha escolhido 24 h continua em 24 h). O teste da página de Sistema passou a rodar na CI.
- [x] Os dois itens abertos de P1 acima: componentes do ramo de conquistas e o editor de nome repetido em Geral.
- [x] N64 com um porte próprio (sem OpenGL), 27/12: ParaLLEl-N64 com imagem pelo angrylion (CPU) e o interpretador, compilado para UWP pela CI. Falta medir a velocidade no console.
- [x] Mais filtros de imagem além do CRT (26/12): TV antiga (linhas e bordas de tubo curvo) e Tela de portátil (grade de LCD). Sem teste no Xbox.
- [x] Jogo em rede onde o núcleo já suporta, parte 1 (27/12): PSP ad hoc, com um servidor público pela internet ou um console da rede como servidor, em Configurações > Emuladores > PSP > Jogo em rede e no menu do jogo. Sem teste no Xbox.
- [x] Jogo em rede, parte 2 (27/12): Dreamcast online. O Flycast agora é compilado com o modem, o Broadband Adapter e o DCNet (ENABLE_MODEM), e o grupo Jogo em rede escolhe o aparelho e liga o DCNet. Sem teste no Xbox.
- [x] N64 mais rápido (27/12): o recompilador x64 do núcleo no pacote, como escolha em Sistema > Processador (começa no interpretador até o teste no console).
- [x] Discos em vários arquivos pelo Portal (27/12): a pasta com o .cue, .gdi ou .m3u e as faixas, em Jogos em pasta, para PlayStation, Saturn, PC Engine CD e Dreamcast; o Portal também apaga um disco que tem a pasta só para ele. Sem teste no Xbox.
- [x] Jogos de vários discos como uma entrada só (30/12): a biblioteca esconde os discos que o .m3u cita, o Portal escreve o .m3u quando ele não vem e aceita .chd no .m3u e o .sbi do LibCrypt. Sem teste no Xbox.
- [x] Jogo em rede, parte 3 (27/12): GameCube com o adaptador de rede embutido do Dolphin ou o XLink Kai, no grupo Jogo em rede. Sem teste no Xbox.
- [x] Jogo em rede, parte 4 (30/12): dois Xbox na mesma rede jogando juntos os clássicos sem rede própria (NES, SNES, Mega Drive, Master System, Game Gear, Game Boy, GBA, PlayStation, PC Engine, Saturn, DS, N64), com Hospedar ou Entrar no grupo Jogo em rede. Sem teste no Xbox.
- [x] Jogo em rede, parte 5 (31/12): os mesmos clássicos pela internet, pela sala online do Arara (a mesma do Switch), sem abrir porta no roteador. Sem teste no Xbox.
- [x] PS2 em rede (30/12): o adaptador de rede do PS2 (Sistema > Rede) agora liga de fato, pelo modo Sockets do XBSX2, para os jogos com servidor da comunidade. Sem teste no Xbox.
- [x] Voltar no tempo no Nintendo DS (27/12): os momentos guardados só com o que mudou entre eles; LT por padrão. Sem teste no Xbox.
- [ ] Clássicos e PS1: travamento ao salvar e sair, e a rodada de testes no Xbox. 27/12: a saída do SwanStation não troca mais de renderizador antes de fechar (o passo pesado antes do travamento); falta confirmar no console.
- Fora do plano: saves na nuvem (decisão do usuário).
- Fora do plano: arcade (decisão do usuário em 27/12). A licença do FinalBurn Neo proíbe uso comercial e não cabe num app GPL; o MAME caberia, mas é pesado demais para compensar no Series S.
