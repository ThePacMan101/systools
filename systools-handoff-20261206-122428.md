# Handoff da atividade de sistemas

## Pedido e contexto

O usuário enviou uma imagem com o enunciado e pediu a implementação da alternativa (e) em um novo arquivo C, seguindo os padrões dos arquivos `organize.c` e `usage.c` do repositório `systools`. A questão pede um relatório com disco, RAM, processos em execução e grupo para cada conta do sistema, gravado em um arquivo de log conhecido. Na leitura do projeto, `usage.c` era um exemplo mínimo de Hello World. `organize.c` forneceu a referência de CLI, com `getopt`, ajuda, saída detalhada e mensagens em inglês.

## Estado da entrega

A alternativa (e) foi implementada em [resources.c](resources.c) e integrada ao [build](build). Os caminhos nesta seção são relativos à raiz do repositório. A última checagem de Git mostrou `build` modificado e `resources.c` como arquivo novo ainda não rastreado. A implementação está concluída e as alterações seguem na árvore de trabalho.

A solução usa o diretório pessoal como escopo da medição de disco, o grupo principal da conta e a soma do RSS dos processos agrupados pelo UID efetivo. O log tem nome fixo, `resources.log`, e é gravado no diretório de execução. Diretórios ausentes ou inacessíveis aparecem como `unavailable`. Consulte o código para o formato exato e a implementação.

Em Linux ou WSL, execute os comandos na raiz do repositório.

```sh
./build
./bin/resources
```

`-h` mostra a ajuda e `-v` também exibe o relatório no terminal.

## Verificação e observações

- O build foi validado no Ubuntu via WSL com `-Werror` e com uma opção inválida para confirmar que falhas de compilação são propagadas.
- Um teste controlado conferiu as 32 contas enumeradas no WSL, seus grupos, a soma de RSS, os PIDs, o consumo de disco e os dois modos de saída. A execução posterior em ambiente real gerou um relatório para as 32 contas e mediu o disco do usuário em execução.
- O checkout do Windows entregou o script `build` com CRLF, que impediu a execução pelo shell do WSL. A cópia de trabalho foi convertida para LF e validada. Se um novo checkout voltar a dar erro de CRLF, verifique o fim de linha antes de investigar o código C.
- A primeira varredura real ultrapassou o limite de 90 segundos do teste. A execução seguinte, sem esse limite, concluiu. A duração depende do tamanho da árvore do diretório pessoal.

## Skills sugeridas

- `diagnosing-bugs` se a próxima sessão receber um relato de falha na compilação, no log ou no desempenho da varredura.
- `orca-cli` se a próxima sessão precisar operar worktrees ou terminais gerenciados pelo Orca.