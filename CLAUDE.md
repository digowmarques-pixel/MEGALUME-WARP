# Lumen — instruções para o Claude

Este arquivo é lido automaticamente pelo Claude Code ao abrir o repositório. Ele resume o projeto e
as regras combinadas com o dono ao longo do desenvolvimento, para que uma sessão nova (ou outra
pessoa) continue de onde parou. O dono fala português: responda em português.

## O que é

Lumen é um media server para Windows no estilo do Millumin: dashboard de cues, timeline, mapping
(perspectiva, malha, máscaras, blend de vários projetores), saídas em projetores, LED (Art-Net/sACN),
OSC/MIDI/DMX, timecode, Spout/NDI, Modo Operador para lojas e licenciamento por computador.
C++20, Dear ImGui (docking), GLFW, OpenGL 3.3, FFmpeg, miniaudio. Visão geral do código no
`README.md` (seção "Estrutura do código") e em `docs/ARQUITETURA.md`.

- **Fonte única:** este repositório (GitHub `digowmarques-pixel/MEGALUME-WARP`, branch `main`).
  Trabalhe direto nele. (Até a 0.10.52 havia uma cópia de trabalho em `/home/user/lumen`, sincronizada
  a cada versão; ela não é mais necessária.)
- **O que mudou em cada versão:** `docs/ROADMAP.md` (a entrada mais recente fica no alto).
- **Roteiro de teste no Windows real:** `docs/TESTE-WINDOWS.md` (itens 13.x, os mais novos no alto
  da seção). A versão atual aparece no início desse arquivo, no `CMakeLists.txt`, no
  `installer/lumen.nsi` e no `README.md`.

## Preparar o ambiente (sessão nova)

```bash
bash scripts/setup-build-env.sh
```

Instala os pacotes (MinGW, NSIS, CMake, bibliotecas, Wine/Xvfb para testes) e baixa o FFmpeg e o GLFW
para Windows em `~/winsdk`. No fim imprime os comandos de compilação. O SDK ASIO da Steinberg (só para
a versão interna) é baixado à mão em https://www.steinberg.net/asiosdk e descompactado em
`~/winsdk/ASIOSDK`.

## Compilar e testar

```bash
cmake -S . -B build && cmake --build build -j && ./build/lumen_tests && bash scripts/test-integration.sh
```

- Windows (pública, sem ASIO): `FORCE=1 bash scripts/build-windows-mingw.sh $FF $GL`
  (`FF` e `GL` = pastas do FFmpeg e do GLFW impressas pelo script de preparo). Sai em `build-mingw/Lumen`.
- Windows ASIO (interna): `FORCE=1 OUT=$PWD/build-mingw-asio ASIO_SDK=~/winsdk/ASIOSDK bash scripts/build-windows-mingw.sh $FF $GL`.
- Conferência rápida do .exe: `/usr/lib/wine/wine64 build-mingw/Lumen/lumen-console.exe --help`
  (precisa dar 0). Em alguns ambientes novos o próprio Wine quebra (`free(): invalid pointer` até em
  `wine64 cmd /c echo`): aí a conferência fica com o workflow `release`, que testa num Windows real.
- Os três pacotes públicos (instalador, portátil, gerador de licenças) saem de
  `bash scripts/package-windows-release.sh ~/winsdk dist`.
- Interface sem monitor: Xvfb + xdotool + `ffmpeg -f x11grab` para capturas. Duas telas
  (notebook + projetor): Xorg com o driver `dummy` e `xrandr --output DUMMY1 --mode 1280x720
  --right-of DUMMY0`; o .exe roda nelas pelo Wine.
- Sanitizers quando mexer em algo delicado (ASan/UBSan; TSan com `-fsanitize=thread`):
  `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined" -DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"`.
  Vazamentos do PulseAudio/ALSA e corridas internas do FFmpeg são do sistema: use arquivos de
  supressão (`LSAN_OPTIONS=suppressions=...`, `TSAN_OPTIONS=suppressions=...`).

## Rotina de cada versão (o dono espera exatamente isto)

1. Subir a versão no `CMakeLists.txt`, `installer/lumen.nsi`, `README.md` e nas primeiras linhas do
   `docs/TESTE-WINDOWS.md`.
2. Entrada nova no `docs/ROADMAP.md` e itens novos 13.x no `docs/TESTE-WINDOWS.md`.
3. `./build/lumen_tests` e `bash scripts/test-integration.sh` passando.
4. Builds Windows pública e ASIO (acima), com `FORCE=1`.
5. Nas duas builds, copiar `docs/*.md` para `Lumen/docs/` e o `README.md` para `Lumen/`; zipar a
   pasta `Lumen`: `Lumen-V-windows-x64.zip` e `Lumen-V-ASIO-teste-interno-windows-x64.zip`.
6. Instalador: `cd installer && makensis -DVERSION=V -DSRCDIR=../build-mingw/Lumen -DOUTFILE=<pasta>/Lumen-V-setup.exe lumen.nsi`,
   e zipar o instalador em `Lumen-V-instalador.zip`.
7. Conferir: Wine `--help` dá 0; `strings lumen.exe | grep V`; nenhum arquivo de chave privada nos zips.
8. Commit e `git push -u origin main`. O push dispara o workflow `release`
   (`.github/workflows/release.yml`): ele compila os pacotes públicos e o gerador de licenças,
   testa num Windows real e publica tudo na página **Releases** do GitHub (release `vV`), com o
   `Lumen-V-setup.exe` e o `lumen-update.json` da atualização automática; depois o job `update-live`
   atualiza um Lumen instalado pelo próprio atualizador, num Windows. Confira se a execução terminou
   bem (`gh api repos/digowmarques-pixel/megalume-warp/actions/runs`). A versão ASIO
   não sai no GitHub (o SDK não fica no repositório): só a entrega direta.
9. Entregar os três `.zip` ao dono como arquivos para baixar. **Ele não consegue baixar `.exe` solto:
   sempre `.zip`.** Arquivos fora da pasta do repositório às vezes não baixam: copie-os para
   `downloads/` dentro do repositório (no `.gitignore`) e envie de lá.

## Regras que não se negociam

- **Chave privada das licenças** (`lumen-chave-privada.txt`): nunca no repositório, no instalador,
  em zips ou em mensagens. Só o dono tem (arquivo `Lumen-licencas-PRIVADO.zip`). O `.gitignore` já
  barra `lumen-chave-privada.txt`, `licencas-emitidas.csv`, `*.lumenlic` e `licencas/`. A chave
  pública está em `src/core/license_key.inc`; o gerador é `tools/lumen-keygen.cpp` (alvo `lumen-keygen`).
- **ASIO:** a build pública sai sem ASIO. A ASIO é só para teste interno, leva `LEIA-ASIO.txt` e
  mantém os avisos de marca da Steinberg (`docs/ASIO-LICENCA.md`). O SDK nunca é commitado.
- **Interface em português.** Toda string nova em `T("...")` ganha a tradução em `src/ui/lang_en.inc`.
  Comentários do código em inglês, como o resto.
- **Mensagens de commit** sem identificadores de modelo; terminam com as linhas de atribuição da sessão.

## Decisões de comportamento já tomadas (não desfazer sem falar com o dono)

- Uma saída só abre na tela com o **mesmo nome e a mesma posição** da escolhida; sem ela, fica fechada
  e volta quando a tela volta (`src/engine/monitors.h`). Nunca cair na tela do notebook (0.10.50).
- Saída na mesma tela da janela do Lumen nunca fica "sempre por cima"; na janela da saída, Esc traz o
  Lumen, Ctrl+P / Alt+F4 fecham as saídas (no Modo Operador só trazem a tela da loja).
- Win+D: saída em outra tela (projetor) volta sozinha, sem roubar o teclado; a da mesma tela do Lumen
  fica minimizada (0.10.52, `OutputManager::keepShowing`).
- Atalhos com Ctrl são lidos dos eventos de tecla (`chord()` em `src/app.cpp`), não do estado do quadro.
- Modo Operador: a loja pode ligar/reabrir as telas, nunca desligar; sair pede o PIN.
- Avaliação de 30 dias; depois, só a marca d'água nas saídas — o show nunca para.
- Atualização automática (0.10.53): avisa e instala só com um clique (Ajuda → Atualizações); nunca
  sozinha, nunca no Modo Operador. Vem da página de Releases deste repositório, que por isso fica
  **público** (decisão do dono). O endereço está em `src/core/update.h`; a lógica (versão, endereço
  aceito, SHA-512) em `src/core/update.cpp`, o download e o instalador em `src/platform/updater.cpp`,
  o modo `/S /UPDATE` em `installer/lumen.nsi`. Portátil e ASIO não se atualizam sozinhas.
- Gravações duráveis com `.bak` (`platform::writeFile`); diálogos de arquivo não congelam o show.
