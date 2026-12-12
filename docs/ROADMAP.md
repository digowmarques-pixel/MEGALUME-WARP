# Roadmap

Ordem pensada para **videomapping** e **instalações interativas**.

## ✅ v0.1
- Motor OpenGL, janelas de saída, vídeo/imagem/geradores, projeto JSON, desfazer
- Dashboard colunas × layers, GO, crossfade
- Mapping: fatias, perspectiva, malha, máscaras com feather
- Saídas: região do canvas, warp por saída, soft edge, test card
- OSC de entrada e mapeamentos com "Aprender"

## ✅ v0.2
- **Áudio**: som dos vídeos, volume/mudo por layer, fade junto com a imagem,
  escolha da placa de som, relógio do áudio sincronizando o vídeo
- **Desempenho**: conversão YUV → RGB na GPU (8–16 bits), decodificação por
  hardware (D3D11VA/DXVA2), HAP / HAP Alpha / HAP Q / HAP Q Alpha direto na GPU
- **Ao vivo**: câmeras e placas de captura (DirectShow), RTSP/SRT/UDP/HTTP,
  receptor **Spout**, entrada compartilhada entre layers e reconexão automática
- **MIDI** de entrada com "Aprender" (via mapeamentos)
- **OSC de saída**: status do cue e ações OSC por coluna
- **Spout de saída** do canvas
- Build para Windows a partir do Linux (MinGW) e verificação no CI

## ✅ v0.3
- **LED mapping** por Art-Net e sACN, com monitor DMX e DMX master

## ✅ v0.4
- **Blend multi-projetor**: assistente de layout, compensação de nível de preto, cor por
  projetor, grade de blend contínua, branco/preto de teste, máscaras por saída,
  identificar saídas, sincronia por DwmFlush no Windows. Validado numericamente
- Saídas abrem só quando solicitado; perspectiva côncava sem distorção

## ✅ v0.5
- Janela **Saídas** no estilo do Millumin (layout, telas, soft edge em px por emenda,
  Tela cheia / Test Card / Grade / Identificar) e página de mapping por saída
  (Slice, Mapping, Máscaras, Cor e blend)
- Coluna com título, notas e tipo de transição (crossfade, corte, fade pelo preto)
- Dashboard: colunas 01, 02… com ▶, linha de transição, coluna de parar e zoom

## ✅ v0.6 (estudo da documentação do Millumin, veja [MILLUMIN.md](MILLUMIN.md))
- **Fim da mídia** por célula: loop, congelar, parar, **disparar a próxima coluna** (auto-follow)
- **Auto-GO** por coluna (espera, contar depois da transição, coluna de destino) com contagem
  regressiva no dashboard; na última coluna volta para a primeira
- **Estados por coluna**: parâmetros de layer gravados na coluna e animados durante a
  transição, com herança das colunas anteriores (◆ na célula)
- **Surfaces**: mapping compartilhado por várias layers
- **Entradas**: teclado (`/key/...`), **DMX de entrada** (Art-Net/sACN), calibrar,
  transformações (linear, chave, alternar, acumular), mapeamento ativo só em algumas colunas
- **Agenda** por horário e dia da semana; projeto que abre as saídas e dispara uma coluna
- **API OSC do Millumin** (`/millumin/action/...`, `/layer:Nome/...`, `/selectedLayer`,
  `/+` `/-`), feedback `launchedColumn`, OSC em texto puro
- Saídas: **atraso em quadros** por projetor e **controles desenhados no projetor**
  (Ctrl+Shift+D); cor por coluna

## ✅ v0.7
- **Máscaras**: curvas bezier (Alt+clique), pilha Mostrar / Esconder aplicada em ordem,
  invertida, opacidade, suavização e escala por máscara, formas prontas (quadrado, círculo,
  triângulo), **importar / exportar SVG** (Illustrator, Inkscape)
- **Warp**: **malha de entrada** (pontos sobre os detalhes da mídia), mudar a divisão sem
  perder a deformação, **duplo clique adiciona linha e coluna** de pontos no lugar clicado
- **Vários canvases** com layers próprias, saída escolhe o canvas, **canvas como mídia**
  (video routing), **blend automático** para projetores fora de grade, **Spout por saída**
  com ou sem janela, LED mapping por canvas

## ✅ v0.8
- **Efeitos ISF** em pilha por layer (20 shaders incluídos, 324 de 327 da coleção oficial
  funcionando, recarga ao vivo), **geradores ISF** na biblioteca, parâmetros por OSC
- **Matte** alpha / luma (e invertidos): uma layer recorta a de baixo
- **Rastreamento de blobs** na câmera, com fundo gravado, prévia e atalhos de mapeamento
- **Design novo**: preto e amarelo, painéis arredondados

## ✅ v0.9
- **Timeline** com keyframes e curvas (opacidade, posição, escala, rotação, cor, volume,
  parâmetros de efeitos, masters), **marcadores** que disparam comandos, loop com
  introdução, GO no fim, ligada a colunas ou por OSC
- **Transições** em shader ISF (6 incluídas), **stinger** e **fader de transição manual**
- **Comandos de equipamentos** por coluna, marcador, agenda e OSC: PJLink (com senha),
  MIDI, DMX (Art-Net/sACN), TCP, UDP, serial, OSC, espera
- **Timecode**: recebe MTC e LTC (roda livre), colunas e timelines no timecode, gera MTC e LTC
- **NDI** (receber; enviar por saída e o canvas), **texto dinâmico** (OSC / arquivo),
  **Arduino pela serial**
- **Acabamento**: salvamento automático com recuperação, mídias ausentes (busca automática
  e por pasta), **modo show**, **instalador** (NSIS), interface em **inglês**, ícone,
  **diagnóstico do sistema** (`--diagnose`) e roteiro de teste ([TESTE-WINDOWS.md](TESTE-WINDOWS.md))

## ✅ v0.10 (desempenho para shows grandes)
- **Envio assíncrono à GPU** (anel de PBOs com fences, cópia em várias threads, HAP
  atualizado no lugar): mesma imagem bit a bit, sem travar o render; **leitura
  assíncrona** para o NDI; medição no diagnóstico e na barra de status
- **Áudio multicanal**: todos os canais da interface, par de saídas ou matriz por layer,
  arquivos 5.1/7.1 nativos ou mixados, modo exclusivo WASAPI, buffer ajustável, medidores
  por canal, LTC em qualquer saída ([AUDIO.md](AUDIO.md))
- **Máquina reserva**: segue a principal pela rede, corrige o tempo dos vídeos com *seek*
  preciso e assume sozinha rodando comandos de troca ([REDUNDANCIA.md](REDUNDANCIA.md))
- *Seek* preciso de vídeo e áudio (também por OSC: `/lumen/layer/<l>/time`)
- Testes de integração no CI (`scripts/test-integration.sh`)

## ✅ v0.10.54
- **Girar a mídia no workspace.** Na ferramenta Escala (E), pegue logo fora de um canto da caixa
  (aparece um anel e a dica "Girar"): a layer gira em volta do centro dela, com o ângulo junto ao
  mouse. Shift: de 15 em 15°; com o ímã ligado, para em 0, 90, 180 e 270° (Ctrl desliga o ímã). É a
  rotação da layer: o campo Rotação (°) em Propriedades → Layer e a timeline acompanham; Ctrl+Z
  desfaz.
- Os quadrados da caixa da Escala acendem antes do clique, como nos outros editores.

## ✅ v0.10.53 — atualização automática
- **Ajuda → Atualizações:** o Lumen procura a versão mais nova na página de Releases do GitHub (ao
  abrir e a cada 6 horas; dá para desligar) e mostra **Versão nova: x.y.z** na barra.
- **Atualizar agora**, um clique: baixa o instalador, confere o tamanho e o SHA-512 publicados (um
  arquivo incompleto ou trocado é recusado), pergunta se quer salvar o projeto, fecha, instala e abre
  de novo no mesmo projeto, com as saídas como estavam. O Windows pede a permissão de administrador.
  Nada é instalado sem o clique; no Modo Operador não aparece nada.
- O instalador ganhou o modo de atualização (`/S /UPDATE`): espera o Lumen fechar, mantém as escolhas
  da primeira instalação (atalho na área de trabalho, arquivos .lumen) e abre o Lumen no fim, sem
  administrador.
- A versão portátil e a interna com ASIO não se atualizam sozinhas (a ASIO seria trocada pela versão
  sem ASIO): mostram o botão da página de downloads.
- Linha de comando: `lumen-console --update-check` (baixa e confere a versão publicada) e
  `--update-install` (instala a versão publicada).
- Cada versão publicada no GitHub leva o `lumen-update.json` e o instalador. Depois de publicar, o
  GitHub testa num Windows de verdade: o Lumen baixa e confere a versão publicada, instala no modo de
  atualização e abre de novo.

## ✅ v0.10.52
- **Win+D (mostrar a área de trabalho) não tira mais a imagem dos projetores.** O Windows minimizava
  as janelas das saídas e, ao voltar para o Lumen, só a janela dele voltava: o projetor ficava com a
  área de trabalho. Agora uma saída em outra tela (projetor) volta na hora, sozinha, sem tirar o
  teclado da janela do Lumen; e, uma vez por segundo, é posta de novo por cima de tudo naquela tela.
  Uma saída na mesma tela do Lumen continua minimizada (para não cobrir a interface): Ctrl+P ou o
  botão de saídas a trazem de volta.
- **Ctrl+P (ligar/desligar saídas) não falha mais.** Os atalhos com Ctrl (Ctrl+P, Ctrl+S, Ctrl+O,
  Ctrl+Z...) passam a ser lidos do próprio evento da tecla: com o programa pesado, soltar o Ctrl no
  mesmo quadro em que o P chegava fazia o atalho se perder. E quando uma saída que estava com o
  teclado fecha, o teclado volta para a janela do Lumen.
- Enquanto a janela do Lumen está minimizada, a tela dela continua conhecida (antes, uma saída na
  tela do notebook virava "sempre por cima"). Uma saída em janela não grava mais a posição de
  minimizada (-32000) e, se aparecer fora de todas as telas, abre na tela do Lumen.
- Uma saída que o sistema empurrou para outra tela (projetor desligado antes de o Lumen saber) volta
  para o lugar dela, nunca fica por cima da tela do notebook.
- **Modo Operador (loja): botão LIGAR TELAS** no alto, vermelho, com o aviso "As telas estão
  desligadas"; com as telas ligadas ele fica verde, **Reabrir telas**: um toque fecha e abre as saídas
  de novo (um projetor mostrando a área de trabalho do Windows volta a ter a imagem). Desligar as
  telas continua fora do alcance da loja.

## ✅ v0.10.51
- **Pontos mais fáceis de pegar em todos os editores.** O ponto sob o mouse acende (e o cursor muda)
  antes do clique; a distância para pegar subiu de 10 para 16 px; ao pegar um ponto um pouco ao lado
  ele não pula mais para baixo do cursor (anda junto com o mouse, bom para ajuste fino).
- **Malha de entrada:** margem em volta da imagem (os pontos da borda e dos cantos podem ser pegos por
  fora), pontos maiores, e os mesmos recursos de vários pontos: Shift/Ctrl+clique, retângulo num espaço
  vazio, Ctrl+A, Esc, setas (Shift: 10 px). Duplo clique num ponto não cria mais linha nova.
- O mesmo no Editor de fatias (forma Livre), nas ferramentas Perspectiva, Malha e Máscara do Workspace,
  na visão da saída e em Saídas → Editar pontos. Onde um ponto da malha fica em cima de um canto da
  perspectiva, o quadrado só é pego bem no centro e o anel em volta continua fácil de pegar.

## ✅ v0.10.50
- **Projetor desligado não prende mais a tela do notebook.** Cada saída só abre na tela que tem o
  mesmo nome **e** a mesma posição da que foi escolhida (o Windows chama quase todas de "Generic PnP
  Monitor": desligado o projetor, a saída ia para o notebook, por cima de tudo). Sem a tela dela, a
  saída fica fechada e volta sozinha quando o projetor liga.
- Uma saída na mesma tela da janela do Lumen nunca fica "sempre por cima": barra de tarefas, Alt+Tab e
  Gerenciador de Tarefas sempre aparecem. Na janela da saída: **Esc** traz o Lumen para a frente;
  **Ctrl+P** e o **X / Alt+F4** fecham as saídas (no Modo Operador só trazem a tela da loja).
- **Malha: vários pontos de uma vez** — Shift/Ctrl+clique adiciona ou tira um ponto, arrastar num
  espaço vazio seleciona os pontos dentro do retângulo, Ctrl+A todos, Esc nenhum; arrastar qualquer
  um deles (ou as setas) move todos juntos. Vale na ferramenta Malha do Workspace (slices e visão da
  saída) e em Saídas → Transformação de saída / Seleção de entrada → Editar pontos.

## ✅ v0.10.49 — licença
- **Licença por computador** (*Ajuda → Licença...*): o Lumen mostra o **código desta máquina**; a
  licença recebida (texto ou arquivo `.lumenlic`) é colada na mesma janela. A licença é assinada
  digitalmente (Ed25519, biblioteca Monocypher): só quem tem a chave privada do autor cria licenças,
  e a verificação funciona sem internet. Pode ter validade (aluguel) e valer para mais de uma
  máquina (principal + reserva).
- **30 dias de avaliação** completa por computador; depois, as saídas (e Spout/NDI) mostram a marca
  "versão de avaliação" — nunca escurece nem interrompe o show. Datas guardadas com verificação (e,
  no Windows, também no registro); relógio atrasado de propósito encerra a avaliação.
- A licença é conferida só ao abrir o Lumen; ativar uma licença tira a marca na hora.
- Linha de comando: `--machine-code` e `--license arquivo.lumenlic`.
- **lumen-keygen** (só para o autor, fora do instalador): gera as licenças (modo guiado com
  duplo clique) e guarda o histórico em `licencas-emitidas.csv`.

## ✅ v0.10.48 — revisão completa para produção
Revisão do código inteiro (6 revisores, um por parte do programa), testes com sanitizers (ASan/UBSan e
TSan), fuzzing dos leitores de arquivo e de rede (milhões de entradas aleatórias), análise estática e
teste de resistência (1 h de cues em loop: memória, threads e arquivos abertos estáveis). Corrigido:
- **Travamentos (o programa fechava):** preset de saídas inválido; texto com caractere cortado (ou OSC
  em Latin-1) ao salvar; projeto com malha gigante; timecode a 0 fps; parâmetro de estado desconhecido
  (projeto de versão mais nova); arrastar uma célula e desfazer no meio; carregar preset na janela
  Saídas; transição cruzada quando outro clipe termina no mesmo quadro; formato de vídeo que o
  conversor não aceita; áudio que muda de 5.1 para estéreo no meio do arquivo.
- **Show parado ou congelado:** velocidade negativa (OSC/MIDI ou arquivo) congelava o clipe e o
  "próxima coluna" nunca vinha; auto-GO de 0 s relançava a coluna a cada quadro; janelas de arquivo,
  diagnóstico, imagem-guia, procura de mídias e porta serial travavam as saídas (agora o show continua
  atrás); placa de captura sem sinal travava o programa ao parar a layer; erro de leitura num disco
  USB/rede congelava o clipe em loop (agora reabre e continua); layer pausada continuava congelada ao
  relançar; ligar o loop depois do fim do clipe; quadro preto no corte enquanto o vídeo novo abre;
  GO duplo no meio de uma transição dava um salto.
- **Perda de dados:** salvar agora grava no disco antes de trocar o arquivo e guarda o anterior como
  `.bak` (aberto sozinho se o arquivo estiver danificado — queda de energia); Arquivo → Sair pergunta
  sobre alterações e não apaga mais o salvamento automático; a recuperação após falha não oferece mais o
  projeto errado nem é sobrescrita; um valor infinito num campo não impede mais de abrir o projeto; as
  configurações da máquina (PIN, reserva, Modo Operador) têm cópia de segurança; as emendas do blend
  são salvas (antes, editar o layout apagava o soft edge); campos de layout, malha, porta e baud só
  aplicam ao terminar de digitar (digitar "12" passava por "1" e apagava os outros projetores).
- **Modo Operador:** fechar a janela (X / Alt+F4) pede o PIN; atalhos (Espaço, B, Ctrl+S, Ctrl+Shift+D)
  desligados; GO por OSC usa o dashboard da loja; PIN só com dígitos (4 a 12), digitado duas vezes; 5
  erros seguidos = espera de 30 s; o dashboard é guardado pelo nome.
- **Equipamentos e saídas:** projetor desligado/desconectado não faz outra saída abrir na tela errada
  (cada saída lembra o monitor pelo nome e posição); a placa de som e a entrada LTC escolhidas voltam
  sozinhas quando reconectadas; MIDI volta depois de desplugar; comandos `osc`/`udp` para nomes de
  rede funcionam; fila de comandos limitada; a máquina principal para de mandar LED/DMX/comandos quando
  a reserva assume; o ffmpeg do conversor não segura mais as portas OSC/sincronia.
- **Outros:** vídeos de celular (girados) aparecem em pé; animações de shader não "engasgam" depois
  de dias ligado; agenda certa na mudança de horário de verão; "Remover colunas vazias" só remove o
  que está realmente vazio no dashboard atual; setas do teclado só mexem no Workspace quando ele está
  em uso; projeto da linha de comando em disco que ainda não montou é aguardado (sem tela de teste);
  o assistente de blend com "escalar conteúdo" também ajusta keyframes, estados e faixas de
  controladores de posição; duplo clique na malha do editor de saída volta a adicionar linhas.

## ✅ v0.10.47
- **Modo Operador: vídeo, tempo e áudio no botão; play só no PLAY** — o botão que está no ar mostra
  o **vídeo passando ao vivo**, uma **linha de tempo** (decorrido / total e o que falta) e o
  **medidor de áudio** ao lado da imagem. Clicar num vídeo agora **só seleciona** (moldura branca,
  "SELECIONADO"); o botão verde **PLAY** embaixo põe o selecionado no ar. Depois do play, o próximo
  da lista já fica selecionado.

## ✅ v0.10.46
- **Modo Operador (loja)** — *Janela → Modo Operador (loja)...*: uma tela simples para quem dá play
  na loja, sem menus, mapping, saídas ou ajustes: os vídeos de um dashboard escolhido em **botões
  grandes** com miniatura (um clique põe no ar), o que está no ar destacado na cor da coluna com
  **"NO AR" e o tempo restante**, e embaixo **Parar, Blackout e Volume**. Para sair, o **cadeado**
  pede o **PIN** (teclado na tela ou do computador; padrão 546500, trocável na janela, guardado
  por computador). Opção **"Abrir sempre no Modo Operador"** (com as saídas ligadas) e linha de
  comando `--operator`. Por trás tudo continua igual; atalhos de edição/saídas ficam desligados

## ✅ v0.10.45
- **Abas e janelas que não se confundem** em todo o programa: aba escolhida clara com linha amarela
  em cima, as outras escuras e contornadas; título das janelas (Saídas, Preview...) numa faixa
  própria — dourada na janela em uso — e borda nas janelas que abrem por cima

## ✅ v0.10.44
- **Máscaras: botão direito num ponto arredonda (bezier) / deixa reto** — não apaga mais.
  Para apagar: selecione o ponto e use **Remover ponto** no painel da máscara (ou a tecla
  Delete). O painel também tem **Arredondar (bezier) / Deixar reto** para o ponto selecionado

## ✅ v0.10.43
- **Ícones de mão e de ímã** no lugar das palavras "Mão" e "Ímã" (barra do workspace e editor
  de slices das Saídas); desenhados pelo Lumen, iguais em qualquer Windows; o nome aparece ao
  passar o mouse

## ✅ v0.10.42
- **Escala da máscara leva os pontos junto** (layers e saídas): o campo Escala aplica o fator nos
  pontos e nas curvas (começa em 1×: arraste ou digite 2 = dobro); projetos antigos com escala
  separada são convertidos ao abrir, sem mudar o desenho
- **Slice duplicado pode ser arrastado**: o slice selecionado (no painel ou no workspace) tem
  preferência no clique; sem seleção, o de cima (o último) é o escolhido
- **Ferramenta Mão** (H) no workspace: arrasta a vista sem editar nada

## ✅ v0.10.41
- **Clicar numa máscara seleciona ela** (ferramenta Máscara): a de cima sob o clique, da layer
  selecionada ou de outra layer do canvas (a layer passa a ser a selecionada); também nas
  máscaras da saída
- **Arrastar dentro da máscara move ela sem Ctrl** ("Adicionar pontos" desligado): a mudança
  anunciada na 0.10.40 não tinha entrado no código; agora entrou (conferido gravando o projeto)

## ✅ v0.10.40
- **Mover a máscara sem tecla**: com "Adicionar pontos" desligado, arrastar dentro da máscara move
  ela inteira (arrastar um ponto move só o ponto; Shift: linha reta). Com "Adicionar pontos"
  ligado o clique cria pontos e o mover é Ctrl+arraste

## ✅ v0.10.39
- **Mais contraste no tema**: painéis mais escuros, campos quase pretos (afundados), botões
  claros com contorno mais visível — botão, campo e fundo bem diferentes
- **Máscaras: Shift deixa a linha reta** (horizontal, vertical ou 45°) até o ponto vizinho, com
  guia amarela; mover a máscara inteira passou para **Ctrl+arraste**
- **Nomes com acento separado** (arquivos vindos de Mac: "SAFADA?O") aparecem certos
  ("SAFADÃO"); o arquivo no disco não muda

## ✅ v0.10.38
- **Lista de telas e slices como no Resolume** (coluna esquerda de Saídas): botão **+**
  (Slice, Máscara de saída), "Projetor → dispositivo (resolução) → slices", o de cima primeiro,
  caixinha liga/desliga em cada slice e **x** para remover o selecionado
- **Painel da tela** (clique no projetor): dispositivo, largura/altura, **cor da tela** (brilho,
  contraste, RGB) e **Guia de saída** — uma imagem da superfície por cima do palco da Transformação
  de saída, com opacidade, só para encaixar (nunca vai para o projetor; salva no projeto)
- No palco só o slice selecionado mostra o nome
- Conforme o manual do Resolume:
  - **Editar pontos** na saída: quadrados grandes nos cantos = perspectiva, quadrados pequenos =
    malha; painel **Warping → Subdivisões X / Y** (−/+)
  - **Contas nos campos** do painel: `1920/3`, `/3`, `*2`, `+100` (Enter, Tab ou clique fora)
  - **Igualar à saída (Match Output Shape)**: no botão direito do slice e no painel da entrada
  - **Caixinha da tela** na lista (desligada = preto, janela aberta), **Opacidade** e **Atraso**
    no painel da tela
  - **Presets de saída**: menu no alto à esquerda — salvar, carregar e abrir a pasta; só as telas e
    os slices, num arquivo `.lumenout`, para usar em qualquer projeto

## ✅ v0.10.37
- **Editor de slices refeito no modelo do Advanced Output do Resolume** (Saídas → projetor):
  abas **Seleção de entrada** e **Transformação de saída**, com
  - **palco** com todos os slices (contorno e nome); clique seleciona, **arrastar move**;
    quadrados mudam o tamanho (Shift: proporcional), **bolas giram** (Shift: de 15 em 15°);
    setas 1 px / Shift 10 px
  - **barra**: zoom (Ajustar, 25–200%, roda do mouse), desfazer/refazer, **Mão** (arrasta a
    vista; botão do meio também), **Ímã** (bordas, centro e outros slices; Ctrl inverte) e
    **Editar pontos / Transformar**
  - **Editar pontos**: na saída, bolas = perspectiva e quadrados = malha (duplo clique adiciona
    linha e coluna); na entrada, os pontos do warping de entrada
  - **painel de propriedades**: X, Y, Esquerda, Topo, Largura, Altura, **Rotação** (entrada e
    saída), Espelhar, **cor por slice** (brilho, contraste, vermelho, verde, azul), malha
- Rotação da parte do canvas na entrada (fora do canvas fica preto); cor por slice
- Desfazer/refazer pelos botões da janela é feito no fim do quadro (antes podia fechar o Lumen)

## ✅ v0.10.36
- **Saídas no estilo do Advanced Output do Resolume**:
  - *Slice*: imagem centralizada, com margem; 8 quadrados (cantos e meios das bordas) maiores,
    que acendem sob o mouse, com cursor de redimensionar; ímã nas bordas do canvas, centro e
    outros projetores; setas movem 1 px (Shift: 10 px). Nos cantos, uma **bola** em volta do
    quadrado: o quadrado muda o tamanho, a bola deforma o canto (liga o warping sozinha)
  - *Mapping*: **perspectiva e malha juntas** — bolas nos cantos (perspectiva) e quadrados nos
    pontos da malha, sem escolher "Cantos/Malha"; duplo clique adiciona linha e coluna
  - **Espelhar ↔ / ↕** por slice; botão direito no slice da lista: **Duplicar, Subir, Descer,
    Remover**

## ✅ v0.10.35
- **Vários slices por saída** (como o Advanced Output do Resolume): em *Saídas*, embaixo do
  projetor selecionado, a lista Slice 1, Slice 2... e **+ Slice**. Cada slice pega a sua parte do
  canvas (aba Slice: retângulo ou warping de entrada) e tem o seu warp no projetor (aba Mapping:
  cantos ou malha, com ímã); são desenhados em ordem, um por cima do outro. Renomear, desligar e
  remover abaixo da lista. O Slice 1 é a saída de antes (leva o soft edge do blend e o layout);
  máscaras e cor valem para a saída inteira. O canvas mostra a área de cada slice
- **Miniatura na aba Célula** (Propriedades): a imagem da mídia da célula; clique abre o Preview

## ✅ v0.10.34
- **Preview de um vídeo antes do GO**: duplo clique numa célula do dashboard ou num item da
  biblioteca (ou botão direito → Pré-visualizar) abre a janela Preview, que toca só aquela mídia,
  **sem som e fora das saídas** (nada muda no ar nem no som do show; funciona no modo show).
  Barra de tempo para avançar, Início, ±5 s, Tocar/Pausar e **Últimos 5 s** para conferir o final
  (para no último quadro; Tocar recomeça)

## ✅ v0.10.33
- **Vídeo novo numa célula congela no último quadro** (em vez de loop): ao arrastar da
  biblioteca, importar ou soltar do Explorer. Imagens, geradores e entradas ao vivo seguem em
  loop; células de projetos já salvos não mudam. O modo continua mudando em Célula → No fim

## ✅ v0.10.32
- **VU de áudio na célula que está tocando** (dashboard): barra vertical à direita da miniatura,
  em dB (-48 a 0 dBFS), verde / laranja a partir de -9 dB / vermelho a partir de -1 dB, com marca
  de pico que segura um instante. Só aparece em mídia com áudio

## ✅ v0.10.31
- **Configuração da coluna em seções recolhíveis** (como Layer / Mapping / Efeitos): Coluna,
  Transição, Auto-GO, Timeline, Comandos, Timecode, Estados, Organizar e Ações OSC abrem e fecham
  pela setinha; Coluna e Transição vêm abertas. O que fica aberto vale para todas as colunas
  durante a sessão. Um ponto verde no título mostra a seção que tem algo configurado

## ✅ v0.10.30
- **Cor da coluna no botão**: a coluna com cor escolhida (Organizar → Cor) pinta o botão inteiro
  com ela, em vez da faixa fina; no ar fica com a cor cheia e borda branca, fora do ar mais escura.
  Texto preto ou branco conforme a cor. Coluna sem cor continua cinza / amarela no ar

## ✅ v0.10.29
- **Ímã preciso no redimensionamento proporcional** (canto sem Shift): a escala única usa o eixo
  que o ímã pegou, então a borda para exatamente na guia (antes usava o eixo que mudou mais e a
  borda ficava alguns pixels fora). Distância de atração 10 px de tela. Conferido gravando o
  projeto: mover, escalar e cantos param nas coordenadas exatas (1000,0; 700,0; 0,0)

## ✅ v0.10.28
- **Ímã** também nos cantos (Perspectiva) e nos pontos da malha das layers, e nos cantos e na
  malha do warp da saída (bordas, centro, outras fatias, os outros cantos e os pontos da mesma
  linha/coluna), com a guia amarela. A janela Saídas segue o botão Ímã; Ctrl inverte
- **Miniaturas sem esticar**: biblioteca, células do dashboard e timeline mantêm a proporção da
  imagem/vídeo original (tarja escura nas sobras)

## ✅ v0.10.27
- **Engrenagem** ao lado da transição de cada coluna (dashboard): abre a configuração da coluna
  (transição, auto-GO, timeline, comandos, timecode, estados, OSC). Em colunas estreitas a
  transição mostra só o tempo ("1.5s"), com o texto completo ao passar o mouse

## ✅ v0.10.26
- **Tab passa para o próximo campo** enquanto se digita (ex.: colunas → linhas da malha,
  x → y → largura → altura); Shift+Tab volta. Fora de um campo o Tab continua sem efeito, para
  nunca deixar o cursor num campo onde o Espaço digitaria em vez de dar GO
- **Saídas → Cor e blend ao lado da tela do mapping**: soft edge, nível de preto e cor do
  projetor numa coluna, com o preview da saída (como vai para o projetor) ao lado; os cantos e a
  malha continuam ajustáveis ali

## ✅ v0.10.25
- **Conversor HAP** dentro do Lumen: botão direito no vídeo → *Converter para HAP...*, botão
  nas propriedades da mídia e *Janela → Conversor HAP* (vários arquivos, ou todos os vídeos do
  projeto que não são HAP). HAP, HAP Q ou HAP Alpha (escolhido sozinho quando o vídeo tem
  transparência); áudio mantido (PCM 24 bits); bordas levadas a múltiplos de 4; vários *chunks*
  em 4K/8K. Fila com progresso e cancelar; o projeto passa a usar o arquivo novo (a layer que já
  está tocando segue com o antigo até o próximo disparo)
- A conversão roda no `ffmpeg.exe` (agora no pacote) em **processo separado**, prioridade baixa
  e no máximo metade dos núcleos: uma falha não derruba o Lumen. Arquivo `.part` até terminar:
  cancelar ou fechar o Lumen não deixa arquivo pela metade
- Linha de comando: `lumen --convert-hap ARQ... [--hap-variant q|alpha]`

## ✅ v0.10.24
- **Confiabilidade no Windows**: notebooks com duas placas (NVIDIA Optimus / AMD) usam a placa
  dedicada; o Windows não dorme, não apaga a tela nem liga o protetor de tela com o Lumen
  aberto; timers de 1 ms; sem *power throttling* (EcoQoS) quando outra janela está na frente;
  prioridade acima do normal
- **Diagnóstico** lista as placas do computador e acusa quando o Lumen está na Intel integrada
  havendo NVIDIA/AMD
- **Travamento** grava `lumen-crash.dmp` (pasta de configurações) para localizar a causa

## ✅ v0.10.23
- **Instalador com o Lumen aberto**: em vez de "Erro ao abrir o arquivo pra gravação:
  avcodec-62.dll", pede para fechar o Lumen (e o console de diagnóstico) e clicar em Repetir.
  O desinstalador faz o mesmo

## ✅ v0.10.22
- **Janela própria do Timecode** (*Janela → Timecode (MTC / LTC)*, em seção separada no menu):
  relógio grande com fps e atraso, Receber (MTC/LTC, roda livre, atraso em quadros) e Gerar.
  Avisa (com botão) quando o MTC está escolhido e o MIDI desligado. Interação e a coluna têm
  um atalho para ela

## ✅ v0.10.21
- **Atraso (quadros)** do timecode recebido (*Interação → Timecode*): acerta o vídeo com o
  som do Reaper/mesa; positivo atrasa o vídeo, negativo adianta (até ±100 quadros)
- Vídeo que segue o timecode fica no quadro: diferenças pequenas (até 0,5 s) são corrigidas
  acelerando ou freando até 10%, sem pular; acima disso, pula

## ✅ v0.10.20
- **Vídeo segue o timecode** (por coluna, ligado por padrão): pausa quando o Reaper para,
  pula quando ele pula (para frente ou para trás); dar play no meio entra na coluna da última
  cue antes daquele ponto, com o vídeo na posição certa
- Opção de teste `--test-timecode` (timecode simulado) e teste de integração da perseguição

## ✅ v0.10.19
- **Coluna no timecode dispara no início**: com o horário em 00:00:00:00 (ou em qualquer ponto
  de onde se dá play no Reaper/mesa), a coluna dispara. Antes o primeiro quadro de MTC já chegava
  ~2 quadros adiante e o horário nunca era "atravessado". Voltar e dar play de novo dispara de novo
- MTC "full frame" (enviado ao posicionar com o transporte parado) só move a posição: não faz o
  relógio andar sozinho nem dispara colunas

## ✅ v0.10.18
- Leitura mais fácil: fonte maior (17 px), texto mais claro, **botões em relevo** (cinza claro
  com contorno), **campos escuros** com contorno, títulos de seção em amarelo claro, Parar e ■
  como botões vermelhos, Remover coluna em vermelho; Mover para a esquerda/direita viraram botões
- **Remover várias colunas de uma vez**: *Lista → Remover colunas...* (ou "Remover várias..." no
  menu da coluna): marque as colunas, com atalhos *Todas*, *Só as vazias* e *Nenhuma*

## ✅ v0.10.17
- **ASIO®** (Windows): saída direta pelos drivers ASIO, todas as saídas da interface, botão
  para o painel do driver, reabre sozinho quando o buffer muda e volta ao WASAPI se o driver
  falhar. Entra só nas versões geradas com o SDK da Steinberg (`ASIO_SDK=` / `LUMEN_ASIO_SDK=`);
  testado com o driver de exemplo do SDK (16 saídas, 48 kHz, parar e reabrir)
- Logo "ASIO compatible" na configuração de áudio e nova janela *Ajuda → Sobre o Lumen*
- `docs/ASIO-LICENCA.md`: o que fazer com o contrato da Steinberg antes de distribuir

## ✅ v0.10.16
- Ferramenta **Escala** (tecla E): caixa amarela com 8 alças em volta da fatia; os cantos mudam
  o tamanho mantendo a proporção (Shift: livre), os lados esticam, o meio move
- **Ímã** (botão na barra): ao mover ou mudar o tamanho, a fatia encaixa nas bordas e no centro
  do canvas, das saídas e das outras fatias, com uma linha-guia amarela. Ctrl inverte na hora
- Workspace abre **enquadrado** e continua enquadrado enquanto os painéis mudam de tamanho
  (até você dar zoom ou mover a vista)
- Fundo do programa **mais claro** (cinza médio-escuro em vez de preto)

## ✅ v0.10.15
- Ordem das layers: **arraste o nome da layer** no dashboard para cima ou para baixo (uma
  linha amarela mostra onde ela entra). A de cima fica na frente; as células vão junto

## ✅ v0.10.14
- Painéis estreitos não sobrepõem mais nada: os botões da Biblioteca, do Dashboard e do
  Workspace descem para a linha de baixo, as dicas são cortadas com "..." (texto inteiro ao
  passar o mouse) e a barra de cima vira duas linhas em telas pequenas (1366 px)
- Mídia com proporção diferente do canvas (ex.: vídeo em pé 1080×1920) **não estica mais**:
  é encaixada inteira com sobras transparentes. Opção por layer em Propriedades → Layer →
  Proporção: Encaixar (padrão), Preencher (corta as bordas) ou Esticar
- Relógio do painel Tempo e barra de tempo ficam **vermelhos nos últimos 10 s**, também com
  o vídeo em loop

## ✅ v0.10.13
- Nova paleta: fundo preto de verdade, painéis cinza bem escuro, menos bordas; o **amarelo**
  continua sendo a marca e o que você aciona. Uma cor por tipo de coisa, só em detalhes finos
  (faixa no título do painel, barra na seção, contornos): **verde** = o que está tocando
  (célula no ar, relógio, barra de tempo, medidores), **ciano** = mapping e saídas,
  **magenta** = máscaras, **roxo** = efeitos e timeline, **laranja** = avisos,
  **vermelho** = parar e blackout

## ✅ v0.10.12
- Arrastar arquivos do Explorer **direto para uma célula** do dashboard: a mídia é
  importada e posta nela; vários arquivos vão para as colunas seguintes (criadas se faltar)

## ✅ v0.10.11
- **Painéis móveis**: arraste qualquer painel (Biblioteca, Workspace, Dashboard, Timeline,
  Propriedades) pela aba para cima, para baixo ou para os lados; o layout fica salvo
  (*Janela → Restaurar layout dos painéis* volta ao original)
- **Vários dashboards** (boards do Millumin): seletor no Dashboard com +, − e nome; cada
  coluna pertence a um; GO / auto-GO andam dentro do dashboard da coluna no ar
- Linhas da malha (warping) desenhadas nas saídas e nas layers
- Projeto novo começa só com o Test card na biblioteca

## ✅ v0.10.10
- **Som com velocidade ≠ 1**: o áudio acompanha de 0,25x a 4x (como fita: o tom muda) e
  continua comandando a imagem; antes ficava mudo
- Saídas → Slice: clicar na área de outro projetor seleciona ele (os nomes aparecem nas áreas)

## ✅ v0.10.9
- **Monitores virtuais**: saídas sem tela aparecem juntas numa janela do Lumen em vez de
  abrir uma janela cada (*Saídas → Saídas sem tela em monitores virtuais*)
- Máscaras: botão **Adicionar pontos** — desligado, clicar não cria ponto por acidente
- Velocidade da célula mudada com o vídeo tocando vale na hora

## ✅ v0.10.8
- Editor de fatias, forma livre: mover um canto corta a imagem nessa forma também no
  canvas (sem esticar), como no Millumin; a malha de entrada de 4 cantos é em perspectiva
- Janelas só se movem pela barra de título (clicar perto de uma alça não arrasta a janela)

## ✅ v0.10.7
- As seções das propriedades da layer começam fechadas

## ✅ v0.10.6
- **Máscaras** como no Millumin: lista com mostrar / esconder em cada uma e os botões
  + (quadrada, redonda, triangular, vazia), ••• (ordem, duplicar, SVG) e −
- **Editor de fatias** (Mapping → *Editor de fatias...*): a mídia com a parte de cada
  fatia; arraste cantos, lados ou o meio; forma retângulo ou livre (4 cantos); + Fatia

## ✅ v0.10.5
- Propriedades só com Layer, Célula e Mídia; **Saídas, Interação, Projeto e LED viram
  janelas** (menu *Janela*)
- Painel **Tempo** mais largo (arraste a divisa) com **linha do tempo**: clique ou arraste
  para levar o vídeo para frente ou para trás
- Corrigido: mudar o *No fim* (ex.: Congelar) com o vídeo tocando agora vale na hora

## ✅ v0.10.4
- Saídas → Slice: **warping** da fatia (os pontos andam sobre a imagem do canvas), como
  no Millumin
- LED mapping escondido por padrão (*Janela → LED mapping* mostra a ferramenta, a aba e
  as fitas)

## ✅ v0.10.3 (mais parecido com o Millumin)
- **Propriedades da layer em seções**: Layer, Mapping, Efeitos, Máscaras e Mídia atual
- **Mapping**: liga/desliga a deformação (*warping*) com a divisão da malha e uma prévia
  de onde a fatia cai no canvas
- **Menu de efeitos** em seções: Cor, Padrão, Especial e Vários (por categoria, com os
  efeitos baixados)
- **Saídas**: soft edge também nas bordas externas (escurece até o preto, para emendar
  com o projetor de outro computador)
- **Menus** como os do Millumin: Lista (layers: subir, descer, solo), Quadro (colunas:
  anterior, próxima, duplicar, remover vazias, nova timeline), Saídas (padrão de teste em
  todas, controles na saída, identificar) e Janela (painéis)

## ✅ v0.10.2
- Clique na célula **só seleciona** (para editar); vai ao ar pelo ▶ da coluna, GO ou
  botão direito → *Disparar só esta célula*
- Painel **Tempo** ao lado do dashboard: mídia no ar em cada layer, tempo restante ou
  decorrido ou sem contador (clique no relógio troca), barra de progresso e **pausa** (imagem e som param e voltam
  juntos, sem estalo; também por OSC e na máquina reserva)
- **Esc** nunca para o show: só fecha menus
- Corrigido: a aba *Projeto* fechava o programa (campo de resolução)

## ✅ v0.10.1 (revisão geral)
Revisão de tudo o que foi feito da v0.1 à v0.10 (código lido por área, sanitizers,
análise estática, testes de cenário e de interface). Corrigidos, entre outros:
- **Travamentos**: comando `tcp` para porta fechada (Linux/macOS), arquivo que não é
  fonte escolhido como fonte, cabeçalho ISF inválido, tabela de cues com muitas colunas
- **Áudio**: deriva do loop, som atrasado em relação ao vídeo, interface de som que
  para (o vídeo congelava), velocidade ≠ 1 que deixava a layer muda, LTC cortado pelo
  master, estalo nos cortes
- **Vídeo**: fechar um stream travado, HAP Alpha-Only, *seek* em .ts, *seek* além do fim,
  fonte lavfi rápida demais
- **Imagem**: malha do warp nas bordas, primeiro quadro com efeito, imagens IMPORTED do
  ISF, efeitos com alpha, master dobrado com matte, queda de brilho no crossfade, blend
  com projetores desalinhados, recorte espelhado, buffers FLOAT
- **Equipamentos**: PJLink no Windows, OSC com tipos raros, DMX por comando somado aos
  LEDs, DNS lento, serial que gastava 100% de CPU depois de desconectar, Arduino
  reiniciando a cada comando
- **Instalador**: não apaga mais os efeitos do usuário, lembra a pasta, inclui o runtime
  do Visual C++ e o `lumen-console.exe`

## ⚠️ Pendente de teste em Windows real
Tudo foi compilado para Windows, mas **ainda não rodou numa máquina Windows**:
Spout, NDI, WASAPI (multicanal e exclusivo), DirectShow, D3D11VA, PBO, WinMM, saída MIDI,
portas COM, a máquina reserva entre dois PCs e o instalador
precisam de um teste de verdade. Siga [TESTE-WINDOWS.md](TESTE-WINDOWS.md).
MTC/LTC e PJLink foram testados com simuladores, não com equipamentos reais.

## 🔜 Próximas tarefas (por prioridade)

1. **Teste no Windows** com o roteiro, corrigindo o que aparecer
2. ASIO (depende da decisão de licença: GPLv3 ou acordo com a Steinberg)
3. Detecção de pessoas por IA (esqueleto) e câmeras de profundidade (Kinect, Orbbec)
4. LUT (.cube) por layer e por saída; transição por layer (fade in/out)
5. Timeline como mídia dentro de uma célula; Auto States
6. Estrutura 3D (anamorfose): importar OBJ, câmera do público, calibração por 6 pontos (DLT)
7. Scripts (JavaScript/QuickJS), gamepad, MSC e ATEM nos comandos
8. Triângulo e cantos soldados nas surfaces; mídias navegador, PDF e captura de tela
