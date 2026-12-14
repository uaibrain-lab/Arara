# Arara — roadmap de navegação e perfil
Diretriz do usuário — 13/12/2026. Implementação pendente, salvo componentes existentes indicados abaixo. Complementa o G0 dos motores; não substitui correções de runtime, saves, Pulse, retorno ou segundo boot.

## P1 — Cabeçalho e navegação
- [ ] Substituir o bloco da marca à esquerda de DrawHeader por avatar circular + nome do perfil local ativo. A marca permanece na identidade visual, splash e demais superfícies pertinentes. Não usar identidade Nextendo em lugar do perfil Arara.
- [ ] Menu flutuante ancorado ao perfil: editar perfil, conquistas, estatísticas, retrospectiva total e trocar perfil. Exportar/importar perfil dentro de edição/gerenciamento, sem duplicar rotas. Uma fonte de verdade no Store de conquistas; avatar padrão ou foto enviada pelo portal já previstos.
- [ ] Centralizar ícones de Início, Biblioteca, Online e Configurações; preservar navegação LB/RB e clique/toque. Exibir rótulo do item em foco/ativo, acessibilidade e contraste, sem depender de ícones ambíguos. Manter relógio e controle/bateria à direita, sem sobreposição em PT-BR/EN/ES ou nomes longos.
- [ ] Adicionar foco real de controle ao cabeçalho e popover: abrir com A, D-pad navega, B fecha e devolve foco, selecionar executa rota; bloquear vazamento de input ao conteúdo atrás e fechamento inadvertido. Usar UiPainter, layout 1280x720 e hit targets reais, sem novo swapchain. Sem troca de perfil durante jogo ou trabalho de perfil incompatível.
- [ ] Integrar os componentes já publicados da branch feature/arara-achievements-ui (verificar HEAD; avatares 9a465a1, portal af62dc6). Não reescrever o seletor nem simular dados.

## P1 — Biblioteca: adicionar jogos
- [x] Existe DrawImportTile, com mesmo Tile dos jogos e ação própria LibraryHit::Import.
- [x] Código: reaproveitar tile + como atalho direto ao portal Arara, em vez de Settings > Files. Abrir/reusar StartPortal e a tela de conexão pareada, mostrar URL/código e orientação breve; retornar à biblioteca e ao foco do tile. Respeitar gates de loading, picker, transferência, storage worker e teardown. Se houver erro, manter alternativa de importação local na seção de arquivos; sem iniciar jogo ou mudar filtro inadvertidamente.
- [x] Código: exibir card com dimensões/estados de foco iguais às capas, texto Adicionar jogos e descrição neutra a todos os motores; remover rótulo NSP · XCI que sugere apenas Switch. Visível em biblioteca completa, inclusive vazia; filtros que não representam coleção completa não precisam misturar ação com resultados. Não duplicar tile.

- [ ] Validar em execução o card +, biblioteca vazia, retorno, importação e foco após rescan, falha de rede e restrições de storage. Código publicado; build e hardware ainda não validados.

## P1 — Configurações
- [ ] Separar categorias Geral, Controles, Emuladores e Armazenamento/Arquivos; preservar páginas funcionais, portas e operações existentes. Geral = opções transversais; Emuladores = Nintendo Switch (Eden), PS2 (XBSX2), Xbox 360 (Xenia), God of War III (motor PS4 dedicado). Dentro de cada motor, abrir submenus reais já disponíveis, reutilizar controles/descrições, mostrar somente opções suportadas. Não fingir que uma opção ou um motor não validado funciona; separar defaults globais do motor e overrides por jogo; não alterar FPS limite ou preferências silenciosamente. Adaptadores de preferências existentes não são prova de integração em execução.
- [x] Código: remover a entrada do atualizador legado nas configurações gerais; identificar a página gráfica e o painel de firmware/chaves como exclusivos do Nintendo Switch enquanto os submenus reais são integrados. Não confundir opções Eden com globais dos demais motores. Validação integrada pendente.
- [x] Código inicial: categoria Emuladores com rotas reais para Eden, ajustes gráficos globais PS2 (seleção de opções usuais) e GoW III (mesmo graphics.cfg da página por jogo). Xenia: submenu de filtro, nitidez, recorte e dithering ligado ao ABI SetDisplay; limite de FPS inalterado. PS2: cinco submenus globais (gráficos, áudio, controles, sistema e salvamentos), 47 opções usuais, edição escalar sem descartar chaves desconhecidas. BIOS e arquivos dos memory cards 1/2 agora selecionáveis globalmente; atalhos de importação direto ao portal. Criação e backup global de memory cards reutilizam o ABI nativo existente, em worker exclusivo, com bloqueio de operações concorrentes. Exportação de memory cards em arquivo pelo portal pareado: enumeração restrita, download do original, handle somente leitura e exclusão de operações concorrentes. Cartões em pasta e opções avançadas ainda pendentes; testes integrados necessários. Validação integrada pendente.
- [ ] Remover editor de nome redundante de System quando perfil universal estiver ligado; migrar valor existente sem perda e apontar para Editar perfil. Preservar conta emulada e saves existentes.

## Fora do escopo — atualização do aplicativo
Diretriz mais recente do usuário: cancelar o atualizador interno enquanto não for possível instalar integralmente pelo próprio app no Xbox. Não implementar feed GitHub, download assistido, novas telas ou integração de update com Device Portal. Preservar código legado desativado e recuperação de versões, sem expor a opção no menu. A importação de jogos, DLCs, updates de jogos e fotos pelo Portal Arara continua normalmente. Preservar dados nas atualizações manuais externas.

## Ordem de entrega
1. Integrar perfil universal e fluxo de dados/avatares; cabeçalho e popover reais.
2. Atalho + para portal com os gates atuais (pode ser implementado independentemente).
3. Configurações agrupadas, rotas reais por motor, reaproveitar páginas.
4. Testes de foco e rotas em todas as línguas, acessibilidade, controle-only, retorno, troca de perfil, importação, retorno ao jogo. Consolidar em candidato integrado; executar testes gratuitos somente quando úteis.

Responsabilidades: Integração central possui cabeçalho, navegação, biblioteca, configurações, portal e pacote; Conquistas possui Store, snapshot de perfil, imagens, páginas/ações de conquistas/perfil e dados de retrospectiva. Coordenar contratos e branches; evitar duplicação e alterações concorrentes. Não declarar conclusão com mock/UI isolada.
