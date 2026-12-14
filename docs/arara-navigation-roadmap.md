# Arara — roadmap de navegação, perfil e atualizações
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
- [ ] Separar categorias Geral, Controles, Emuladores, Armazenamento/Arquivos e Atualizações; preservar páginas funcionais, portas e operações existentes. Geral = opções transversais; Emuladores = Nintendo Switch (Eden), PS2 (XBSX2), Xbox 360 (Xenia), God of War III (motor PS4 dedicado). Dentro de cada motor, abrir submenus reais já disponíveis, reutilizar controles/descrições, mostrar somente opções suportadas. Não fingir que uma opção ou um motor não validado funciona; separar defaults globais do motor e overrides por jogo; não alterar FPS limite ou preferências silenciosamente. Adaptadores de preferências existentes não são prova de integração em execução.
- [ ] Remover editor de nome redundante de System quando perfil universal estiver ligado; migrar valor existente sem perda e apontar para Editar perfil. Preservar conta emulada e saves existentes.

## P2 — Atualizações seguras
- [x] Updater e telas de versão, aviso, progresso, notas e assistência já existem. ProductionRuntime está deliberadamente sem chave e sem check automático; URLs de upstream Jadyx não são feed Arara.
- [ ] Criar política própria de release Arara: repositório/canal oficiais definidos pelo mantenedor, manifesto update.json assinado com chave exclusiva, update.sig, tamanho/hash SHA-256, versão crescente, identidade/publisher/arquitetura do APPX, dependências e origem permitida. Substituir URLs JulianDr14/jadyx só depois da definição do feed e validação; chave privada nunca no app/repo. Download verificado e retomável, espaço livre, notas, estado de atualização e tratamento de falhas. Não instalar ZIP/branch ou executável arbitrário do GitHub. Sem release, deploy, compra ou geração de assinatura final sem autorização.
- [ ] Em Configurações > Atualizações mostrar versão instalada, Verificar atualizações, versão disponível, notas e opção baixar/instalar assistido. Quando feed indisponível, estado honesto, sem falha de boot nem falsa versão.
- [ ] Xbox Dev Mode: docs/xbox/xbox_updater.md registra falhas reais de auto-instalação por diferença DefaultAccount/UserMgr0 e isolamento loopback. Usar fluxo existente de download verificado + Device Portal assistido via telefone/PC, instalar sobre o app sem desinstalar; nenhuma promessa de auto-instalação até prova real e recuperação segura. Não expor credenciais do Device Portal. Antes de substituir pacote, preservar perfis, saves, Pulse, histórico e conquistas; nunca recomendar desinstalação como fluxo normal.
- [ ] Validar atualização e segunda abertura em Series S, pacote rejeitado, downgrade, interrupção/retry, identidade errada, hash/assinatura inválidos, dados preservados. Sem APPX final ou teste manual parcial antes de candidato integral.

## Ordem de entrega
1. Integrar perfil universal e fluxo de dados/avatares; cabeçalho e popover reais.
2. Atalho + para portal com os gates atuais (pode ser implementado independentemente).
3. Configurações agrupadas, rotas reais por motor, reaproveitar páginas.
4. Updater: UI + política própria assinada e validação assistida; depende de definição de feed/identidade/chaves pelo mantenedor.
5. Testes de foco e rotas em todas as línguas, acessibilidade, controle-only, retorno, troca de perfil, importação, retorno ao jogo, atualização sem perda. Consolidar em candidato integrado; executar testes gratuitos somente quando úteis.

Responsabilidades: Integração central possui cabeçalho, navegação, biblioteca, configurações, portal, pacote e updater; Conquistas possui Store, snapshot de perfil, imagens, páginas/ações de conquistas/perfil e dados de retrospectiva. Coordenar contratos e branches; evitar duplicação e alterações concorrentes. Não declarar conclusão com mock/UI isolada.
