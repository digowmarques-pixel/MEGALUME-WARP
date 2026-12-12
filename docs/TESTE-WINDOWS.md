# Roteiro de teste no Windows

O Lumen é compilado e testado automaticamente (Linux e Windows no GitHub Actions),
mas várias partes só podem ser conferidas numa máquina de verdade, com projetor,
placa de vídeo, câmera e equipamentos. Este roteiro leva cerca de 2 horas.
Marque cada item; quando algo falhar, anote o número do item e mande junto o
relatório do diagnóstico (passo 0).

**Material ideal**: PC com placa de vídeo dedicada e 2 saídas (ou 1 monitor + 1
projetor), um vídeo H.264 e um HAP, uma webcam, um controlador MIDI USB, um
celular com TouchOSC (ou qualquer app OSC), e — se tiver — um projetor com PJLink,
um Arduino e o NDI Tools.

## 0. Instalação e diagnóstico

- [ ] 0.1 Instale com `Lumen-0.10.54-setup.exe` (ou descompacte o .zip). O atalho
      aparece no Menu Iniciar, e arquivos `.lumen` abrem com o Lumen.
- [ ] 0.2 Menu Iniciar → *Lumen (console de diagnóstico)*. O relatório abre no Bloco
      de Notas (também fica em `%APPDATA%\Lumen\diagnostico.txt`).
      **Não pode ter [FALHA]**. Confira: GPU correta (não "GDI Generic" / "Microsoft
      Basic Render"), monitores, saída de áudio, controlador MIDI, câmera.
- [ ] 0.3 Abra o Lumen normal. A janela abre maximizada, preta e amarela, sem erro.
      Se fechar sozinho: rode `lumen-console.exe` e envie o texto do console
      (e `%APPDATA%\Lumen\lumen.log`, se existir).

## 1. Mídia e reprodução

- [ ] 1.1 Arraste um vídeo H.264, um HAP e uma imagem PNG para a biblioteca. As
      miniaturas aparecem.
- [ ] 1.2 Arraste o vídeo para uma célula e clique no ▶ da coluna: toca com som, sem engasgar.
      A barra de baixo mostra ~60 fps.
- [ ] 1.3 *Projeto → Decodificação por hardware* ligada: um vídeo 4K H.264/HEVC
      toca liso. Em *Mídia* aparece "Decodificação por hardware: d3d11va".
- [ ] 1.4 Espaço (GO), Shift+Espaço, B (blackout). Esc fecha um menu aberto e **não** para o vídeo.
- [ ] 1.5 Transições: crossfade, corte, pelo preto e uma *Shader (ISF)* (ex.:
      T_Circulo) entre duas colunas.

## 2. Saídas, mapping e blend

- [ ] 2.1 *Saídas...*: escolha o monitor do projetor como destino e abra as saídas
      (Ctrl+P). Tela cheia, sem bordas, no monitor certo.
- [ ] 2.2 Perspectiva (M) e Malha (G) numa layer: a imagem deforma ao arrastar.
- [ ] 2.3 Warp da saída inteira (*Editar no workspace*) e Ctrl+Shift+D (controles
      desenhados no projetor).
- [ ] 2.4 Com dois projetores: *Assistente de blend* 2×1, padrão *Grade de blend*.
      As linhas coincidem na emenda; com *Branco* a emenda some ajustando gamma.
- [ ] 2.5 Fechar e abrir as saídas várias vezes; desligar e ligar o cabo do
      projetor com o Lumen aberto (não pode travar).

## 3. Efeitos e texto

- [ ] 3.1 *+ Efeito* numa layer: Desfoque, ChromaKey, Caleidoscópio. Parâmetros
      respondem na hora.
- [ ] 3.2 Edite um `.fs` da pasta `effects` no Bloco de Notas e salve: o efeito
      recarrega sozinho.
- [ ] 3.3 *+ Gerador → Texto (dinâmico)*: acentos (ç, ã, é) aparecem certos.
      Mande `/layer:<nome>/text "Olá"` por OSC.

## 4. Entradas ao vivo

- [ ] 4.1 *+ Ao vivo*: a webcam aparece na lista e mostra imagem.
- [ ] 4.2 *Blob tracker* com a webcam: *Gravar fundo*, passe a mão na frente — os
      blobs aparecem.
- [ ] 4.3 Spout: abra um programa que envia Spout (ex.: o demo do Spout, Resolume,
      TouchDesigner). Ele aparece em *+ Ao vivo → Spout*.
- [ ] 4.4 Envie a saída por Spout e receba no outro programa.
- [ ] 4.5 NDI (com o NDI Tools instalado): *+ Ao vivo → NDI* mostra as fontes;
      *NDI desta saída* aparece no *NDI Studio Monitor*.

## 5. Controle

- [ ] 5.1 OSC: TouchOSC no celular para o IP do PC, porta 8000. `/lumen/go` funciona.
      O Windows pergunta sobre o firewall na primeira vez: permita.
- [ ] 5.2 MIDI: *Aprender* num mapeamento e mexa um fader do controlador.
- [ ] 5.3 Teclado como entrada (`/key/a`) e DMX de entrada (se tiver mesa de luz).
- [ ] 5.4 Fader de transição manual: coluna com *Manual (fader)*, mova o fader da
      barra de cima (e por MIDI).

## 6. Timeline e timecode

- [ ] 6.1 Crie uma timeline, faixa *Opacidade*, duas chaves; ligue à coluna. Ao
      disparar a coluna a opacidade anima.
- [ ] 6.2 Marcador com `/lumen/go`: a timeline dispara a próxima coluna.
- [ ] 6.3 MTC: gere MTC a partir de uma timeline numa saída MIDI (loopMIDI cria uma
      porta virtual) e receba em outro programa (ou no próprio Lumen).
- [ ] 6.4 LTC: toque um arquivo de áudio LTC (ou um gerador) na entrada de linha;
      *Receber → LTC* mostra o timecode correndo; a timeline com *timecode* segue.

## 7. Equipamentos

- [ ] 7.1 PJLink: cadastre o projetor, use *Ligar*, *Fechar obturador*. O estado
      aparece ao lado.
- [ ] 7.2 Comandos numa coluna (`pjlink`, `midi`, `dmx`, `tcp`, `wait`) — veja o
      resultado no Monitor OSC.
- [ ] 7.3 Arduino: carregue o exemplo de `docs/DISPOSITIVOS.md`, ligue a serial
      e use *Aprender* com o potenciômetro.
- [ ] 7.4 LED: uma fita por Art-Net/sACN (ou o *Monitor DMX* se não tiver fita).

## 8. Acabamento

- [ ] 8.1 Edite um projeto sem salvar e mate o processo pelo Gerenciador de Tarefas
      (depois de 1 minuto). Ao abrir o projeto, o Lumen oferece *Recuperar*.
- [ ] 8.2 Mova a pasta do projeto (com as mídias) para outro lugar e abra:
      as mídias são encontradas sozinhas. Renomeie uma mídia: ela fica vermelha
      na biblioteca e *Procurar mídias ausentes...* resolve.
- [ ] 8.3 Modo show (Ctrl+Shift+L ou botão *Editar/SHOW*): não dá para editar, mas
      GO, B e masters funcionam.
- [ ] 8.4 *Idioma / Language → English*: a interface muda para inglês; reabra o
      programa e continua em inglês.
- [ ] 8.5 Desinstale pelo *Configurações → Aplicativos*: os projetos e mídias do
      usuário continuam onde estavam.

## 9. Desempenho, áudio multicanal e reserva (v0.10)

- [ ] 9.1 Três ou quatro vídeos 4K H.264 ao mesmo tempo: a barra de baixo mostra
      *GPU: ... MB/s* e o fps fica estável. Compare com *Envio assíncrono à GPU*
      desligado (anote os dois valores de fps e de ms por quadro).
- [ ] 9.2 Um vídeo 8K (H.265 ou HAP): toca sem engasgar? Anote a placa de vídeo.
- [ ] 9.3 Interface de áudio multicanal: *Canais* mostra todos; uma layer em *Saídas 3-4*
      sai nas saídas 3 e 4; a matriz manda um canal para uma saída escolhida.
- [ ] 9.4 Um arquivo 5.1: com placa de 6+ canais sai em 6 saídas; com placa estéreo
      sai mixado (centro nos dois lados).
- [ ] 9.5 Modo exclusivo ligado: *Em uso* diz "exclusivo"; o som não estala com buffer
      de 5 ms.
- [ ] 9.6 Duas máquinas na rede (veja docs/REDUNDANCIA.md): GO na principal muda a
      reserva; tirar o cabo de rede da principal faz a reserva assumir em ~1 s e rodar
      o comando de troca.
- [ ] 9.7 Envio NDI de uma saída 4K: o fps do Lumen não cai em relação ao NDI desligado.

## 10. Resistência (show longo)

- [ ] 10.1 Deixe um projeto com auto-GO em loop rodando por 8 horas com as saídas
      abertas. Anote o uso de memória no começo e no fim (não pode crescer sem
      parar) e se houve algum engasgo.
- [ ] 10.2 Abra o projeto pela pasta *Inicializar* do Windows (`shell:startup`)
      com *Ao abrir o projeto → Abrir as saídas* e reinicie o PC: o show volta sozinho.

## 11. Correções da revisão (v0.10.1) que só o Windows confirma

- [ ] 11.1 Num PC (ou máquina virtual) **sem** o *Visual C++ Redistributable*: o Lumen
      abre sem erro de `VCRUNTIME140.dll` ou `MSVCP140.dll`, e o atalho *Lumen (console
      de diagnóstico)* abre o console.
- [ ] 11.2 Instale uma versão antiga numa pasta escolhida (ex.: `D:\Lumen`), coloque um
      `.fs` seu em `effects` e instale a 0.10.1 por cima: o instalador já sugere
      `D:\Lumen`, o seu `.fs` continua lá e o atalho do Menu Iniciar aparece também
      para outro usuário do PC.
- [ ] 11.3 *Executar o Lumen* no fim do instalador: arrastar um vídeo do Explorer para
      a biblioteca funciona (o Lumen não abriu como administrador).
- [ ] 11.4 Com um vídeo tocando **com som**, renomeie uma mídia do projeto e use
      *Arquivo → Procurar mídias ausentes...*: a janela de escolher pasta abre.
- [ ] 11.5 PJLink: o estado aparece (ligado / desligado / ligando). Com o projetor fora
      da tomada, um comando `pjlink` dá erro em ~3 s e as próximas linhas da coluna
      não ficam esperando.
- [ ] 11.6 Arduino: o comando `serial COM3@9600 ...` disparado três vezes seguidas
      não reinicia a placa (o LED *L* não pisca de novo e os relés não voltam ao
      início). Tire o cabo USB da porta que está **recebendo** e ponha de volta: a
      seção Serial mostra "desconectada: tentando..." e volta a ler sozinha.
- [ ] 11.7 Com um vídeo com som tocando, desconecte a interface de áudio USB: o vídeo
      continua andando; ao reconectar (ou escolher outra saída), o som volta.
- [ ] 11.8 Interface com mais de 32 canais (ex.: Dante Virtual Soundcard, MADI): uma
      layer em *Saídas 33-34* sai nas saídas 33 e 34. Com *Canais* diferente do que a
      interface tem, o som sai nas saídas certas (não dobrado nem trocado).

## 12. Dashboard e tempo (v0.10.2)

- [ ] 12.1 Clicar numa célula só a seleciona (borda branca, aba *Célula*); nada vai ao ar.
      O ▶ da coluna, Espaço ou botão direito → *Disparar só esta célula* põem no ar.
- [ ] 12.2 Painel *Tempo* (à direita do dashboard): com um vídeo tocando, o relógio conta
      o tempo restante; clicar nele mostra o decorrido. Nos últimos 10 s fica laranja.
- [ ] 12.3 ⏸ pausa imagem e som; ▶ continua do mesmo ponto, com o som em sincronia e sem estalo.
- [ ] 12.4 Esc com vídeo tocando: nada para. Com um menu aberto, Esc só fecha o menu.
- [ ] 12.5 Aba *Projeto*: abre normalmente; mudar a resolução e apertar Enter aplica.

## 13. Interface estilo Millumin (v0.10.3)

- [ ] 13.1 Propriedades de uma layer: seções Layer, Mapping, Efeitos, Máscaras e Mídia atual.
      Em Mapping, ligar *Deformação (warping)* mostra a malha; a prévia acompanha.
- [ ] 13.2 *+ Efeito*: seções Cor, Padrão, Especial e Vários.
- [ ] 13.3 *Saídas...* com 1×1: soft edge nos quatro lados; 200 px à esquerda escurece a
      borda esquerda do projetor até o preto.
- [ ] 13.4 Menus Lista, Quadro, Saídas e Janela: cada item faz o que diz.
- [ ] 13.5 *Saídas... → Mapping → Slice*: ligar *warping* e arrastar um canto deforma a
      imagem do projetor; desligar volta ao retângulo.
- [ ] 13.7 Janela → Propriedades das saídas / Interação / Projeto abrem como janelas; o painel
      da direita fica com Layer, Célula e Mídia.
- [ ] 13.8 Painel Tempo: arrastar a divisa à esquerda dele o alarga; clicar ou arrastar na
      linha do tempo leva o vídeo (com som) para aquele ponto.
- [ ] 13.9 Com um vídeo em loop tocando, mudar *No fim* para *Congelar*: ele para no último quadro.
- [ ] 13.10 Máscaras: + → Máscara redonda cria a máscara; o modo mostrar / esconder muda na
      própria linha; − remove.
- [ ] 13.11 Mapping → Editor de fatias...: arrastar um lado muda a parte da mídia usada;
      *Livre (4 cantos)* deixa mover cada canto.
- [ ] 13.12 Várias saídas sem tela (monitor virtual) + Ctrl+P: uma só janela "Monitores
      virtuais" com todas; nenhuma janela extra do Windows.
- [ ] 13.13 Máscara: com *Adicionar pontos* desligado, clicar no workspace não cria ponto;
      ligado, cria.
- [ ] 13.14 Mudar a velocidade da célula com o vídeo tocando muda na hora.
- [ ] 13.15 Vídeo com som a 1,5x: o som continua (mais agudo) e em sincronia com a imagem.
- [ ] 13.16 Saídas → Mapping → Slice: clicar na área de outro projetor o seleciona.
- [ ] 13.17 Arrastar a aba "Biblioteca" para baixo das Propriedades: ela fica lá; fechar e
      abrir o Lumen mantém; *Janela → Restaurar layout dos painéis* volta ao original.
- [ ] 13.18 Dashboard: no seletor, + cria outro dashboard; GO num dashboard não pula para
      as colunas do outro.
- [ ] 13.19 Saídas → Mapping → Malha: as linhas da malha aparecem entre os pontos.
- [ ] 13.20 Arrastar 2 vídeos do Explorer para uma célula: o 1º entra nela, o 2º na coluna
      seguinte; os dois aparecem na biblioteca.
- [ ] 13.21 Cores: célula no ar, relógio e barra de tempo verdes (vermelhos nos últimos 10 s, mesmo em loop);
      cantos/malha das fatias e saídas em ciano; máscaras em magenta; Parar e ■ em vermelho;
      cada seção das Propriedades com sua barrinha colorida.
- [ ] 13.22 Arraste a borda da Biblioteca e do Dashboard para deixá-los estreitos: os botões
      descem de linha e nada fica por cima de outro botão. Com a janela em 1366 px, a barra de
      cima vira duas linhas.
- [ ] 13.23 Ponha um vídeo em pé (1080×1920) num canvas 16:9: ele aparece inteiro, sem esticar,
      com as laterais transparentes. Em Layer → Proporção, teste Preencher e Esticar.
- [ ] 13.24 Com 2 layers, arraste o nome da de cima para baixo da outra: a ordem troca, as
      células vão junto e a imagem que estava atrás passa para a frente.
- [ ] 13.25 Ao abrir o programa, o canvas aparece inteiro no Workspace (enquadrado).
- [ ] 13.26 Escala (E): arraste um canto da fatia: muda o tamanho sem deformar; com Shift, deforma;
      os lados esticam numa direção só.
- [ ] 13.27 Ímã ligado: arraste a fatia perto da borda da saída: ela encaixa. Com Ctrl, não encaixa.
      Desligue o Ímã: não encaixa (e fica desligado ao reabrir).
- [ ] 13.28 (versão com ASIO) Projeto → Áudio: a interface aparece como "ASIO: ..." e o logo
      ASIO compatible aparece embaixo. Escolha-a: "Em uso" mostra o driver e os canais; o som sai.
      "Painel do driver ASIO..." abre a janela do fabricante; mude o buffer lá: o som volta sozinho.
- [ ] 13.29 Ajuda → Sobre o Lumen: versão e (na versão com ASIO) o logo e a frase da Steinberg.
- [ ] 13.30 Lista → Remover colunas...: "Só as vazias" marca as colunas sem mídia; "Remover N
      coluna(s)" apaga só as marcadas, do dashboard atual.
- [ ] 13.31 Leitura: botões (claros, com contorno) se distinguem dos campos (escuros); títulos de
      seção em amarelo; Parar e ■ vermelhos.
- [ ] 13.32 Timecode MTC do Reaper: coluna com *Disparar no timecode* em 00 00 00 00; Reaper no
      zero, play: a coluna dispara. Stop, volte ao zero, play: dispara de novo. Com o Reaper
      parado, mover o cursor não dispara nada.
- [ ] 13.33 Vídeo segue o timecode: Cue 1 em 00:00:00:00 e Cue 2 em 00:00:30:00. Play no Reaper,
      pause: o vídeo pausa junto. Play: continua do mesmo ponto. Leve o cursor para 00:00:40:00 e
      dê play: entra a Cue 2, 10 s adiante. Volte para 00:00:05:00: Cue 1, em 5 s.
- [ ] 13.81 Notebook + projetor (Estender), saída no projetor, saídas abertas: desligue o projetor (ou tire
      o cabo). A saída some; o notebook continua com o Lumen, a barra de tarefas e o Gerenciador de
      Tarefas. Religue: a saída volta no projetor.
- [ ] 13.82 Escolha a tela do notebook para a saída: clique na imagem e aperte Esc → o Lumen vem para a
      frente; Ctrl+P (ou Alt+F4) na imagem fecha as saídas.
- [ ] 13.83 Malha 4×4 (ferramenta Malha, G): arraste um retângulo em volta de 4 pontos → ficam brancos;
      arraste um deles: os 4 andam juntos; setas também. Shift+clique tira/adiciona; Ctrl+A todos.
      O mesmo em Saídas → Transformação de saída → Editar pontos.
- [ ] 13.90 Ferramenta Escala (E), uma layer selecionada: passe o mouse logo fora de um canto da caixa →
      anel aceso e a dica "Girar". Arraste: a imagem gira em volta do centro, o ângulo aparece junto
      ao mouse e no projetor. Com Shift, de 15 em 15°. Perto de 90°, para em 90 (ímã ligado). O campo
      Rotação (°) em Propriedades → Layer mostra o mesmo valor; Ctrl+Z volta.
- [ ] 13.91 Primeira atualização automática: num computador com a 0.10.53 instalada, abra o Lumen →
      "Versão nova: 0.10.54" na barra → Ajuda → Atualizações → Atualizar agora (veja o item 13.88).
- [ ] 13.88 Atualização automática (a partir da 0.10.54, quando houver uma versão mais nova que a
      instalada): abra um projeto salvo, abra as saídas. Em até um minuto aparece "Versão nova: ..." na
      barra. Ajuda → Atualizações → Atualizar agora: baixa (barra de progresso), pede a permissão de
      administrador, o Lumen fecha, instala e abre sozinho no MESMO projeto, com as saídas abertas.
      Ajuda → Atualizações mostra a versão nova. O atalho da área de trabalho continua (ou continua
      ausente, se você não tinha marcado).
- [ ] 13.89 Sem internet: Ajuda → Atualizações → Procurar agora mostra "Não foi possível..." e o show
      segue normal. Recuse a permissão de administrador: "nada foi instalado", o Lumen continua aberto.
      Na versão portátil, aparece "baixe a versão nova na página de downloads" e o botão abre o GitHub.
- [ ] 13.85 Notebook + projetor (Estender), saída no projetor, vídeo rodando: aperte **Win+D**. O
      notebook mostra a área de trabalho, o projetor continua com o vídeo. Volte ao Lumen pela barra
      de tarefas: tudo normal. Repita com Win+M. Ctrl+P desliga e liga as saídas sempre, várias vezes
      seguidas (também logo depois do Win+D).
- [ ] 13.86 Modo Operador: desligue as saídas antes de entrar (ou por OSC /millumin/action/exitFullscreen):
      aparece o botão vermelho LIGAR TELAS e o aviso; toque: o vídeo volta no projetor e o botão fica
      verde, "Reabrir telas". Toque em "Reabrir telas": a imagem pisca e volta.
- [ ] 13.87 Com as saídas abertas, clique na imagem do projetor e aperte Ctrl+P (fecha as saídas); em
      seguida, Ctrl+P na janela do Lumen abre de novo.
- [ ] 13.84 Malha de entrada (Propriedades → Mapping → Malha de entrada...): passe o mouse perto de um
      ponto → ele acende antes do clique. Pegue o canto superior esquerdo por FORA da imagem e arraste.
      Pegue um ponto um pouco ao lado: ele não pula para o cursor. Retângulo em volta de 4 pontos,
      arraste um: os 4 andam juntos; Ctrl+A, Esc e setas funcionam. Mesmo teste nas ferramentas
      Perspectiva, Malha e Máscara, no Editor de fatias (forma Livre) e em Saídas → Editar pontos.
- [ ] 13.77 Licença: num PC sem licença, a barra mostra "Avaliação: 30 dia(s)"; Ajuda → Licença mostra o
      código da máquina (Copiar funciona). Reinstale o Lumen: o código é o mesmo.
- [ ] 13.78 Cole uma licença de OUTRO computador → "Esta licença é de outro computador". Cole a deste
      computador → "Licenciado para ..."; a marca da barra some.
- [ ] 13.79 Teste vencido (peça uma licença de validade passada ou aguarde): as saídas mostram a faixa
      "LUMEN · VERSÃO DE AVALIAÇÃO"; ativar a licença tira a faixa na hora, sem parar o vídeo.
- [ ] 13.80 lumen-keygen.exe (duplo clique): gere uma licença; o arquivo .lumenlic aparece na pasta
      "licencas" e a linha em licencas-emitidas.csv.
- [ ] 13.71 Produção: salve o projeto duas vezes → ao lado aparece `show.lumen.bak`. Apague o
      conteúdo do `show.lumen` (deixe vazio) e abra: o Lumen abre o .bak e avisa.
- [ ] 13.72 Arquivo → Salvar como... com um vídeo no ar e as saídas abertas: o vídeo continua
      passando nos projetores enquanto a janela de arquivo está aberta.
- [ ] 13.73 Modo Operador: o X da janela e Alt+F4 pedem o PIN; Espaço e B não fazem nada; 5 PINs
      errados → "aguarde 30 s". Em "Trocar PIN", "1234" e "1235" → "os dois não conferem".
- [ ] 13.74 Com 2 projetores: desligue/desconecte o 1º; a saída 2 continua no projetor 2 (a 1 some).
      Religue: a 1 volta para o projetor 1.
- [ ] 13.75 Vídeo de celular gravado em pé: aparece em pé (miniatura e saída).
- [ ] 13.76 Placa de som USB: desconecte durante o show (o som vai para o padrão) e reconecte: em
      até ~5 s o som volta para a placa USB.
- [ ] 13.70 Modo Operador: clique num vídeo → só fica "SELECIONADO" (nada entra no ar). Aperte PLAY →
      entra no ar: o botão mostra o vídeo passando, a linha de tempo andando e o medidor de áudio
      (num vídeo com som). O próximo vídeo fica selecionado sozinho.
- [ ] 13.69 Janela → Modo Operador: escolha o dashboard e "Entrar": só os botões grandes, Parar,
      Blackout e Volume. Clique num vídeo: entra no ar ("NO AR" com tempo). Cadeado → PIN errado é
      recusado; 546500 volta à tela completa. Marque "Abrir sempre": feche e abra o Lumen.
- [ ] 13.68 Máscara: botão direito num ponto → fica arredondado (alças aparecem); de novo → reto.
      Clique num ponto → no painel "Ponto N": Remover ponto apaga só ele. Barra: ícones de mão e ímã.
- [ ] 13.67 Mapping → Duplicar uma fatia; selecione a cópia e, com Selecionar (V), arraste no workspace:
      só a cópia anda. Ferramenta Mão (H): arrastar move a vista, nada muda no mapping.
- [ ] 13.66 Máscara (da layer ou da saída): Escala 2 → dobra de tamanho e os pontos ficam nos cantos
      do desenho; arraste um ponto: ele está onde aparece.
- [ ] 13.65 Ferramenta Máscara (K): clique dentro de uma máscara: ela fica selecionada (pontos
      aparecem), mesmo de outra layer. Arraste por dentro, sem Ctrl: ela se move inteira.
- [ ] 13.64 Máscara com "Adicionar pontos" desligado: arraste dentro dela (sem tecla): a máscara toda
      se move. Ligado: o clique cria ponto; Ctrl+arraste move.
- [ ] 13.63 Importe um vídeo com "Ã"/"Ç" no nome vindo de Mac: a biblioteca e o Preview mostram o nome certo.
- [ ] 13.62 Máscara (K): arraste um ponto segurando Shift: a linha até o vizinho fica reta
      (horizontal/vertical/45°). Ctrl+arraste dentro da máscara move a máscara inteira.
- [ ] 13.61 Presets (alto à esquerda) → Salvar como... "Sala A". Abra outro projeto, Presets → Sala A:
      as telas e slices voltam iguais; o resto do projeto não muda.
- [ ] 13.60 Na Largura digite "/2" + Enter: metade. "1920/3" dá 640. Botão direito no slice →
      Igualar à saída: a entrada pega o tamanho/posição da saída.
- [ ] 13.59 Transformação de saída → + Editar pontos: quadrados grandes nos cantos (perspectiva),
      pequenos (malha); Subdivisões X +1 cria pontos no meio. Desmarque a caixinha do projetor: preto.
- [ ] 13.58 Clique em "Projetor 1" na lista: o painel mostra Dispositivo, tamanho, Cor da tela e Guia
      de saída. Carregue uma foto da superfície: aparece por cima do palco da saída (Opacidade), não
      no projetor. Salve e abra: o guia volta.
- [ ] 13.57 Botão + → Slice cria um slice; a caixinha desliga/liga; o x remove o selecionado.
- [ ] 13.56 Saídas → projetor → Transformação de saída: clique num slice e arraste (move); puxe um
      quadrado (tamanho), uma bola (gira); Editar pontos: bolas = perspectiva, quadrados = malha.
      Painel: mude X, Largura, Rotação, Brilho, Vermelho. ↶ desfaz sem fechar o programa.
- [ ] 13.55 Seleção de entrada: arraste a parte do canvas, gire pela bola, mude Rotação no painel;
      no projetor o conteúdo gira (fora do canvas fica preto). Ímã liga/desliga pelo botão.
- [ ] 13.54 Saídas → Mapping: as bolas dos cantos mexem a perspectiva e os quadrados os pontos da
      malha, na mesma tela. Espelhar ↔ / ↕ inverte o slice no projetor.
- [ ] 13.53 Saídas → Slice: puxe cantos e meios de borda (quadrados), mova por dentro, use as setas
      (1 px) e Shift+setas (10 px); a bola do canto deforma (liga o warping). Botão direito num
      slice da lista: Duplicar, Subir, Descer, Remover.
- [ ] 13.52 Selecione uma célula: Propriedades → Célula mostra a miniatura do vídeo; clique abre o Preview.
- [ ] 13.51 Saídas → Mapping de um projetor → "+ Slice" (coluna da esquerda): aba Slice, escolha outra
      parte do canvas; aba Mapping, arraste os cantos do Slice 2 para outro lugar do projetor. No
      projetor (Tela cheia) aparecem as duas partes. Salve, feche e abra: os slices voltam iguais.
- [ ] 13.50 Com uma cue no ar, dê duplo clique noutra célula: abre o Preview tocando aquele vídeo;
      o projetor e o som do show não mudam. Arraste a barra, "Últimos 5 s" (para no último quadro),
      ▶ Tocar recomeça. Feche a janela. Também pela biblioteca (duplo clique).
- [ ] 13.49 Arraste um vídeo para uma célula vazia e dê GO: no fim ele congela no último quadro
      (Célula → No fim mostra "Congelar no último quadro"). Uma imagem ou gerador continua em loop.
- [ ] 13.48 Dê GO num vídeo com som: a célula no ar mostra um VU à direita que sobe e desce com
      o áudio (vermelho nos picos perto de 0 dB). Vídeo sem som: sem VU.
- [ ] 13.47 Engrenagem da coluna: cada seção abre/fecha pela setinha; abra só Timecode, feche e abra
      outra coluna: fica igual. Coluna com timecode ligado mostra um ponto verde em "Timecode".
- [ ] 13.46 Dê uma cor a uma coluna (engrenagem → Organizar → Cor): o botão da coluna fica nessa
      cor (mais escura); ao dar GO nela, cor cheia com borda branca.
- [ ] 13.45 Uma imagem quadrada (ou vertical) numa célula: a miniatura não estica, fica com tarjas.
- [ ] 13.44 Ímã ligado: arraste um canto (Perspectiva) ou um ponto da malha perto da borda/centro
      do canvas ou do canto de outra fatia: gruda, com linha amarela. Segure Ctrl: não gruda.
      O mesmo nos cantos da saída (Saídas → Mapping).
- [ ] 13.43 Dashboard: ao lado de "crossfade 1.0s" de cada coluna há uma engrenagem; clicar nela
      abre a configuração da coluna. No modo show (Ctrl+Shift+L) a engrenagem some.
- [ ] 13.42 Saídas → Cor e blend: os controles ficam à esquerda e a imagem da saída à direita.
      Mude Soft edge → Esquerda e Brilho: a imagem muda na hora (e no projetor).
- [ ] 13.41 Saídas → Mapping: clique no 1º campo da malha, digite 10, Tab: o cursor vai para o 2º
      campo. Enter, depois Espaço: dá GO. Sem nenhum campo ativo, Tab não faz nada.
- [ ] 13.40 Com um vídeo tocando, converta outro vídeo grande: o que está no ar não engasga
      (anote o fps no rodapé antes e durante). Feche o Lumen no meio: não sobra `.part` nem ffmpeg
      no Gerenciador de Tarefas.
- [ ] 13.39 Botão direito num vídeo H.264 da biblioteca → Converter para HAP... → Converter: a
      janela Conversor HAP mostra o progresso; ao terminar, Propriedades → Mídia mostra
      "nome-hap.mov" e Codec: hap (GPU). Teste também HAP Q e um .mov com transparência (HAP Alpha).
- [ ] 13.38 Notebook com NVIDIA/AMD: Ajuda → Diagnóstico mostra "GPU: NVIDIA…/AMD…" (não Intel)
      e a lista "Placa no computador". Se aparecer FALHA de placa integrada, siga o caminho dito.
- [ ] 13.37 Deixe o Lumen aberto, sem mexer, mais tempo que o "desligar a tela" do Windows:
      a tela não apaga, o PC não dorme e o protetor de tela não entra. Feche o Lumen: volta ao normal.
- [ ] 13.36 Com o Lumen aberto, rode o instalador novo: aparece "O Lumen está aberto…" com
      Repetir/Cancelar (sem erro de avcodec-62.dll). Feche o Lumen, Repetir: instala normal.
- [ ] 13.35 Janela → Timecode (MTC / LTC) abre a janela do timecode: relógio grande igual ao do
      Reaper, Atraso (quadros) e Gerar. Com MIDI desligado e MTC escolhido, aparece "Ativar MIDI".
- [ ] 13.34 Janela → Timecode → Atraso (quadros): com o Reaper tocando, ponha +10: o vídeo
      atrasa (~0,3 s) sem pular; volte a 0: alcança o som. Ache o valor em que imagem e som batem.
- [ ] 13.6 LED escondido: sem botão LED, sem aba LED; *Janela → LED mapping* mostra tudo de volta.

## Como relatar

Para cada falha: número do item, o que aconteceu, o relatório do diagnóstico
(*Ajuda → Diagnóstico do sistema → Copiar*) e, se possível, uma foto ou vídeo.
