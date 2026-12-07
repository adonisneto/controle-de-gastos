# Controle de Gastos Pessoais

Sistema em modo texto para registrar despesas, consultar totais por categoria, acompanhar limites e listar os maiores gastos do mês.

## Requisitos

- C++11
- Somente biblioteca padrão
- Compilador `g++`

## Como compilar

Na pasta raiz do projeto:

```bash
g++ -std=c++11 -Wall -Wextra src/*.cpp -Iinclude -o sistema
```

## Como executar

```bash
./sistema
```

O programa cria ou utiliza `dados.txt` na pasta em que é executado. Esse arquivo é ignorado pelo Git. Ao escolher a opção 8, os dados são salvos.

## Organização

- `Categoria`: nome da categoria e limite de gastos.
- `Data`: validação e representação de datas.
- `Gasto`: descrição, valor, data e categoria; também define a comparação usada para ordenar os maiores gastos.
- `ControleGastos`: regras de cadastro e consultas, sem entrada ou saída de tela.
- `Persistencia`: leitura e gravação dos dados em arquivo.
- `interface`: menu, leitura do teclado e mensagens.
- `main`: ponto de entrada do programa.

## Persistência e tratamento de erros

A classe `Persistencia` carrega os dados para um objeto temporário e só transfere os dados para o controle quando o arquivo inteiro é válido. Assim, um arquivo malformado não deixa o sistema parcialmente carregado.

Erros de leitura e gravação são comunicados por exceções (`std::runtime_error` ou `std::invalid_argument`). A interface usa `try` para executar as operações e `catch` para apresentar a mensagem sem encerrar o menu. A ausência de `dados.txt` é tratada como primeira execução.

Na gravação, o sistema escreve primeiro em `dados.txt.tmp` e depois usa `std::rename` para substituir o arquivo final. No Linux, a substituição é atômica; o arquivo anterior não é removido antes da troca.

## Cenários de teste

Execute cada cenário a partir da pasta raiz:

```bash
rm -f dados.txt dados.txt.tmp && ./sistema < exemplos/cenario1.txt
rm -f dados.txt dados.txt.tmp && ./sistema < exemplos/cenario2.txt
rm -f dados.txt dados.txt.tmp && ./sistema < exemplos/cenario3.txt
rm -f dados.txt dados.txt.tmp && ./sistema < exemplos/cenario4.txt
rm -f dados.txt dados.txt.tmp && ./sistema < exemplos/cenario5.txt
```

Os cenários usam dados de exemplo. Para testar a persistência, execute o programa, cadastre uma categoria e um gasto, encerre pela opção 8 e abra o programa novamente para consultar os dados.

## Onde uso a STL

Utilizo recursos da biblioteca padrão do C++ para trabalhar com os dados e os arquivos do sistema. Uso `std::string` para armazenar textos, como nomes de categorias e descrições de gastos. Na persistência, utilizo `std::ifstream` e `std::ofstream` para ler e gravar os dados em arquivos.

## Como usei a IA

Utilizei o ChatGPT como apoio na revisão do código, principalmente na implementação do tratamento de exceções e na segurança da leitura e gravação dos arquivos. Pedi ajuda para identificar possíveis falhas e sugerir cenários de teste. Depois, analisei as alterações, compilei o programa e executei os testes para verificar se o comportamento estava correto.

## Evolução

Nesta etapa, aprimorei o tratamento de erros na leitura e na gravação dos dados. Aprendi que carregar os dados em um objeto temporário evita que um arquivo inválido deixe o sistema parcialmente atualizado. Também testei situações como arquivo corrompido e falha ao salvar, verificando que o programa informa o problema e preserva os dados anteriores.
