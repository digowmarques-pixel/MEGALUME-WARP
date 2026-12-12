# Como retomar o Lumen do zero

Para o caso de a conversa com o Claude se perder ou ser apagada. Nada do aplicativo depende da
conversa: o código, o histórico de cada versão e as instruções de trabalho estão neste repositório.
O que só você tem são as licenças (a chave privada).

## 1. O que guardar, e onde

| O quê | Onde fica | Por quê |
|---|---|---|
| O código-fonte e o histórico | GitHub: repositório **MEGALUME-WARP** (`digowmarques-pixel`) | É o aplicativo. Sem ele, não há como corrigir nem criar versões novas. |
| `Lumen-licencas-PRIVADO.zip` (chave privada + `lumen-keygen.exe` + `licencas-emitidas.csv`) | Só com você: pen drive guardado **e** gerenciador de senhas (ou cofre) | Sem a chave privada não dá para emitir licenças. Ela não pode ser recriada. |
| Os instaladores entregues (`Lumen-x.y.z-instalador.zip`) | Página **Releases** do GitHub (sempre a versão atual, com o gerador de licenças) e uma pasta sua (Drive, HD externo) | Para reinstalar numa loja mesmo sem poder compilar. |
| Uma cópia do código (`.zip`) | Junto com os instaladores | Se um dia perder o acesso ao GitHub. |

Cuidados:

- **GitHub:** o repositório fica **público**: a atualização automática do Lumen baixa as versões
  novas da página de Releases, e isso só funciona sem login. Se um dia torná-lo privado, os Lumens
  instalados deixam de encontrar versões novas. Ative a verificação em duas etapas da conta e guarde
  os códigos de recuperação: quem entrar na sua conta poderia publicar uma "versão" para as lojas.
- **Cópia do código:** no GitHub, botão verde **Code → Download ZIP**. Faça isso de vez em quando,
  por exemplo a cada versão nova.
- **Licenças:** toda vez que emitir licenças novas, o `licencas-emitidas.csv` muda. Atualize a cópia
  guardada. Ele é a lista dos seus clientes e dos códigos das máquinas.

## 2. Baixar o Lumen e o gerador de licenças

No GitHub, no repositório **MEGALUME-WARP**, clique em **Releases** (coluna da direita). A versão
atual sempre está lá: o instalador, o programa sem instalar e o gerador de licenças. Cada versão nova
enviada ao GitHub é compilada, testada num Windows e publicada ali sozinha. O gerador não traz chave
nenhuma dentro: ele só emite licenças com o seu `lumen-chave-privada.txt` ao lado.

## 3. Voltar a trabalhar com o Claude

1. Abra **claude.ai/code** e comece uma **sessão nova**.
2. Escolha o repositório **MEGALUME-WARP**. Se ele for privado e não aparecer na lista, conecte o
   GitHub em claude.ai → Settings → Connectors (GitHub) e libere o repositório.
3. Na primeira mensagem, escreva algo assim:

   > Este é o Lumen, meu media server. Leia o CLAUDE.md e o docs/ROADMAP.md. Prepare o ambiente com
   > scripts/setup-build-env.sh e compile para conferir que está tudo certo. Depois quero [o que você
   > quer mudar].

O Claude lê o `CLAUDE.md` sozinho. Lá estão o projeto, os comandos, a rotina de cada versão
(instalador em `.zip`, versão ASIO interna, testes) e as regras: a chave privada nunca entra no
repositório, a interface é em português, e outras. O `docs/ROADMAP.md` conta tudo o que foi feito,
versão por versão.

Só uma coisa precisa ir à mão, e só para a versão ASIO interna: o SDK ASIO da Steinberg. Baixe-o em
https://www.steinberg.net/asiosdk, aceitando a licença deles, e envie-o ao Claude quando ele pedir.

## 4. Se a chave privada se perder

Não há como recuperá-la. O caminho é trocar o par de chaves:

1. Numa sessão com o Claude (ou com um programador), gere chaves novas com
   `lumen-keygen novas-chaves`. Isso cria um `lumen-chave-privada.txt` novo e um
   `lumen-chave-publica.txt`.
2. Os números de `lumen-chave-publica.txt` substituem os de `src/core/license_key.inc`.
3. Gere uma versão nova do Lumen e instale-a nas lojas.
4. As licenças antigas deixam de valer: emita licenças novas. Os códigos das máquinas estão no
   `licencas-emitidas.csv`. Se ele também se perdeu, cada loja mostra o código em
   **Ajuda → Licença**.
5. Guarde a chave nova como no item 1 deste guia.

## 5. Se perder o acesso ao GitHub

Use a cópia `.zip` do código. Crie um repositório novo (público, por causa da atualização
automática), envie o conteúdo do zip e comece a sessão do Claude por ele. Tudo o que o repositório
precisa está no zip.

Atenção: os Lumens já instalados procuram versões novas no endereço antigo (ele está no código, em
`src/core/update.h`). Com o repositório novo, troque esse endereço, publique uma versão e instale-a
à mão uma vez em cada computador; daí em diante eles se atualizam pelo repositório novo.

## 6. Sem o Claude

Qualquer programador C++ consegue continuar. O `README.md` explica como compilar no Windows (Visual
Studio + vcpkg) e no Linux, e o `scripts/setup-build-env.sh` monta num Linux tudo o que é preciso
para gerar o `.exe` e o instalador.
