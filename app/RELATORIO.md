# Relatório: o cofre em `safe.json`

IMD0029 · Estrutura de Dados Básicas I · 2026.2 · Trabalho final

`make testes SAN=1` imprime `todas as etapas passaram`, sem erro do sanitizer nem vazamento, e o código compila sem aviso com `-Wall -Wextra -std=c11`.

## 1. O grupo e a divisão do trabalho

| Etapa | Arquivos | Quem conduziu | Quem revisou |
|---|---|---|---|
| 1 · dicionário | `dict.c` | Caio Victor Fernandes Freire | Caio e Matheus |
| 2 · arquivo e programa | `arquivo.c`, `cofre.c` | Matheus Kauã Neri da Silva | Matheus e Luisa |
| 3 · entradas seguras | `segredo.c`, `cofre.c` | Luisa Pinheiro Cavalcante Lemos | Luisa, Caio e Matheus |
| Relatório | `RELATORIO.md` | grupo | grupo |

Como revisamos: Todos conduzimos e lemos o código e rodamos `make etapaN SAN=1` antes do merge.

## 2. A tabela hash (`dict.c`)

### 2.1 Função hash: djb2

```
h = 5381
para cada byte c da chave:  h = h * 33 + c      (aritmética de 64 bits sem sinal)
balde = h mod m
```

A função é aplicada a todos os bytes da chave e é a **mesma** na inserção, na busca, na remoção e no redimensionamento.

**Por que djb2.** É curta, rápida (uma multiplicação por 33 vira deslocamento e soma) e, ao contrário da soma dos bytes, depende da **ordem** dos caracteres: `"k12"` e `"k21"` caem em baldes diferentes. As chaves do cofre são escolhidas pelo próprio usuário (não vêm de um atacante), então não precisamos de uma função com chave secreta como a SipHash do cenário C4.

**Experimento** (`experimento/hash_experimento.c`, métricas do simulador de `cenarios.html`). Comparamos a soma dos bytes (a primeira versão do grupo), djb2 e FNV-1a em três conjuntos de chaves que o grupo usou: nomes de serviços reais, `k1..k300` (o teste de volume da etapa 2) e `chave0..chave1999` (o teste de 2000 chaves da etapa 1). `m` é o número de baldes que o cofre teria de fato com o limite 0,75; repetimos com `m` menor para forçar α perto de 1.

*cmp/busca* = média de comparações de chave numa busca bem-sucedida (achar o k-ésimo nó da lista custa k). *Razão unif.* = cmp/busca dividido pelo esperado para uma hash uniforme, `1 + (n−1)/(2m)`: perto de 1 é bom, bem acima de 1 é ruim. *Colisões* = chaves que não são as primeiras do seu balde.

| conjunto | função | n | m | α | cmp/busca | razão unif. | maior balde | colisões | baldes vazios |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| serviços | soma | 60 | 128 | 0,47 | 1,33 | 1,08 | 3 | 17 | 85 |
| serviços | **djb2** | 60 | 128 | 0,47 | **1,23** | **1,00** | 3 | 13 | 81 |
| serviços | FNV-1a | 60 | 128 | 0,47 | 1,22 | 0,99 | 3 | 12 | 80 |
| serviços | soma | 60 | 64 | 0,94 | 1,72 | 1,18 | 6 | 25 | 29 |
| serviços | **djb2** | 60 | 64 | 0,94 | **1,57** | **1,07** | 4 | 24 | 28 |
| serviços | FNV-1a | 60 | 64 | 0,94 | 1,40 | 0,96 | 3 | 20 | 24 |
| k1..k300 | soma | 300 | 512 | 0,59 | 5,92 | 4,58 | 19 | 253 | 465 |
| k1..k300 | **djb2** | 300 | 512 | 0,59 | **1,24** | **0,96** | 2 | 72 | 284 |
| k1..k300 | FNV-1a | 300 | 512 | 0,59 | 1,14 | 0,88 | 3 | 41 | 253 |
| chave0..1999 | soma | 2000 | 4096 | 0,49 | 26,02 | 20,91 | 75 | 1917 | 4013 |
| chave0..1999 | **djb2** | 2000 | 4096 | 0,49 | **1,08** | **0,87** | 2 | 165 | 2261 |
| chave0..1999 | FNV-1a | 2000 | 4096 | 0,49 | 1,23 | 0,98 | 3 | 416 | 2512 |
| chave0..1999 | soma | 2000 | 2048 | 0,98 | 26,02 | 17,49 | 75 | 1917 | 1965 |
| chave0..1999 | **djb2** | 2000 | 2048 | 0,98 | **1,46** | **0,98** | 4 | 767 | 815 |
| chave0..1999 | FNV-1a | 2000 | 2048 | 0,98 | 1,43 | 0,96 | 5 | 680 | 728 |

**O que o experimento mostra.**

- A **soma dos bytes** é aceitável só com poucas chaves bem diferentes entre si. Com chaves parecidas (`k1..k300`, `chave0..1999`) ela é desastrosa: a soma de `"chave"` + dígitos cabe numa faixa de poucas centenas de valores, então 2000 chaves ocupam só 83 baldes de 4096 e uma busca custa em média 26 comparações (21 vezes o uniforme), com um balde de 75 nós. Dobrar `m` não ajuda nada, porque o problema é a faixa de valores da função, não a tabela.
- **djb2 e FNV-1a** ficam sempre perto do uniforme (razão entre 0,87 e 1,07) e com maior balde de 2 a 5. Nenhuma das duas é claramente melhor nas nossas chaves: djb2 ganha nas 2000 chaves sequenciais, FNV-1a nas 300 e nos nomes de serviço com α alto. Ficamos com djb2 por ser a mais simples de escrever e explicar, sem perda mensurável.

Para reproduzir:

```bash
gcc -Wall -Wextra -std=c11 -O2 experimento/hash_experimento.c -o hexp && ./hexp
```

### 2.2 Colisões: encadeamento separado

Cada balde é uma lista ligada simples; um nó guarda a cópia da chave, a `Entrada` (com cópias de `valor`, `sal` e `nonce`) e o ponteiro `prox`. A inserção de chave nova é no início da lista.

**Por que encadeamento e não endereçamento aberto.** O cofre remove chaves com frequência (`--remove`). Com encadeamento a remoção apenas tira o nó da lista: não há lápides, não há lápides contando na carga e não há degradação da sondagem depois de muitas remoções. O custo extra (um ponteiro e um `malloc` por nó) é irrelevante para um cofre de dezenas ou centenas de chaves. Também é a estrutura que já tínhamos da Lista vista em aula.

### 2.3 Limite de carga e redimensionamento

- `m` começa em 8, ou no menor valor 8 × 2^k em que a capacidade sugerida a `dict_criar` cabe com α ≤ 0,75 (`dict_criar(0)` vale e dá 8 baldes).
- Antes de inserir uma chave **nova**, se `(n + 1) / m > 0,75` a tabela **dobra** e todos os nós são reespalhados com a mesma função hash. Os nós são reaproveitados (só os ponteiros `prox` mudam: nada é copiado) e o vetor antigo é liberado.
- Trocar o valor de uma chave existente nunca redimensiona, porque `n` não muda.
- A tabela não encolhe: o cofre roda uma operação por execução, então a tabela só vive o tempo de carregar o arquivo, fazer uma operação e gravar.

**Por que 0,75.** Com encadeamento α pode passar de 1, mas o experimento mostra que em α ≈ 0,5 a busca custa ~1,1 a 1,2 comparações e em α ≈ 1 já custa ~1,5. Com 0,75 a tabela oscila entre α = 0,375 (logo depois de dobrar) e 0,75, ou seja, buscas em torno de 1,2 a 1,4 comparações, gastando no máximo uns 2,7 ponteiros vazios por chave.

### 2.4 Custo das operações de `dict.h`

`n` = pares, `m` = baldes, α = n/m ≤ 0,75, `L` = tamanho da chave (calcular a hash, comparar e copiar a chave custam O(L)).

| Operação | Esperado | Pior caso | Observação |
|---|---|---|---|
| `dict_criar` | O(m) | O(m) | `calloc` dos baldes |
| `dict_destruir` | O(n + m) | O(n + m) | visita todos os baldes e nós |
| `dict_inserir` | O(1 + α) amortizado | O(n + m) | o pior caso é a inserção que dobra a tabela; como ela dobra, o custo do reespalhamento se divide pelas inserções anteriores (O(1) amortizado) |
| `dict_buscar` | O(1 + α) | O(n) | O(n) só se todas as chaves caíssem no mesmo balde |
| `dict_remover` | O(1 + α) | O(n) | sem lápide |
| `dict_tamanho` | O(1) | O(1) | campo `n` |
| `dict_carga` | O(1) | O(1) | `n / m` |
| `dict_percorrer` | O(n + m) | O(n + m) | |

(Multiplique por O(L) para incluir o trabalho com os bytes da chave.)

## 3. O programa `cofre`

### 3.1 Custo de cada operação

Toda execução **carrega o arquivo inteiro** (`B` bytes, `n` entradas) e, se algo mudou, **grava o arquivo inteiro** de volta. Então nenhuma operação do cofre é O(1): todas são pelo menos O(B).

| Etapa | Custo |
|---|---|
| `arquivo_carregar` | O(B) para ler o arquivo para a memória e percorrê-lo uma vez + n inserções O(1) amortizadas = **O(B)** esperado |
| `arquivo_salvar` | `dict_percorrer` O(n + m) + escrever O(B) + `rename` = **O(B)** (m ≤ 2,7 n) |
| Argon2id | O(1) em relação a n, mas **caro**: 19 MiB de memória e 2 passadas; na prática domina o tempo de toda operação segura |
| XChaCha20-Poly1305 | O(tamanho do valor) |

| Comando | Entrada comum | Entrada segura |
|---|---|---|
| `--get` | carregar O(B) + buscar O(1) | carregar + buscar + Argon2id + decifrar |
| `--add` | carregar + buscar + inserir + **gravar** O(B) | carregar + buscar + Argon2id + cifrar + inserir + gravar |
| `--set` | carregar + buscar + inserir (troca) + gravar | carregar + buscar + **2 × Argon2id** (um para conferir a senha com o sal antigo, outro com o sal novo) + decifrar + cifrar + gravar |
| `--remove` | carregar + remover + gravar | carregar + Argon2id + decifrar (conferir a senha) + remover + gravar |

Os erros de chave (código 2) e de argumentos (código 1) são detectados antes de pedir a senha, então não pagam o Argon2id.

### 3.2 Decisões do `main`

- Os argumentos são conferidos antes de abrir o arquivo (código 1 mesmo com `safe.json` inválido).
- Um `safe.json` fora do formato (incluindo chave repetida, campo desconhecido, `sal`/`nonce` sem 32/48 dígitos hexadecimais minúsculos, ou `valor` seguro com número ímpar de dígitos ou menos que a tag) sai com o código 4 sem gravar nada.
- `--set` e `--remove` de entrada segura exigem a senha certa: a tag é conferida antes de mexer. Com a senha errada nada é impresso nem gravado e o código é 3.
- A chave só é impressa **depois** que o arquivo foi gravado com sucesso.
- Gravação atômica: escreve em `safe.json.tmp`, confere `ferror` e `fclose`, e faz `rename` por cima do original.

## 4. De onde vêm os bytes aleatórios

O sal (16 bytes) e o nonce (24 bytes) vêm da chamada de sistema `getrandom(2)` do Linux, que lê do gerador criptográfico do kernel (o mesmo de `/dev/urandom`, mas que bloqueia até o gerador estar inicializado). O laço repete a chamada até receber todos os bytes. **Nunca** usamos `rand()`, que é previsível.

Sal e nonce são sorteados **a cada cifragem**, inclusive no `--set`; por isso nenhum sal, nonce ou cifrado se repete no arquivo, mesmo quando dois valores e duas senhas são iguais. Com 24 bytes de nonce aleatório, a chance de repetir um nonce é desprezível.

Senha, chave derivada, a área de memória do Argon2id e o texto decifrado passam por `crypto_wipe` antes de sair do escopo.

## 5. O que o arquivo revela a quem o abre sem a senha

Quem abre o `safe.json` sem nenhuma senha vê:

1. **Todas as chaves**, inclusive as das entradas seguras (`"banco"`, `"wifi casa"`...): revela quais serviços a pessoa usa.
2. **Quais entradas são seguras** (`"safe": true`) e o valor em claro das comuns.
3. **O tamanho exato de cada valor seguro**: o `valor` tem `2 × (tamanho + 16)` dígitos, então uma senha de 8 caracteres é distinguível de uma de 20.
4. **O número de entradas**.

Além disso, o dado associado protege só cada entrada isolada. Um atacante com acesso de escrita não consegue ler nem forjar um valor, mas consegue **apagar** uma entrada inteira ou **voltar** uma entrada a uma versão antiga (copiando `sal`, `nonce` e `valor` de uma cópia anterior do arquivo), e a decifragem continua dando certo.

**É aceitável?** Para o propósito deste trabalho, sim: o objetivo era um dicionário com entradas cifradas e senha por entrada, e o conteúdo dos segredos fica protegido (confidencialidade e integridade de cada valor). Para um cofre de verdade, não: o nome do serviço e o tamanho da senha já são informação útil para um atacante.

**O que mudaria para esconder:**

- **Tamanho dos valores:** preencher (*padding*) o texto até um múltiplo fixo, por exemplo 64 bytes, antes de cifrar, guardando o tamanho real dentro da parte cifrada.
- **Nomes das chaves:** usar chaves cegas (cenários C6/C7): a chave da tabela passa a ser `HMAC(K_índice, nome)` e o nome real vai cifrado dentro do valor. Isso exige uma senha mestra para derivar `K_índice`.
- **Tudo de uma vez, inclusive remoção e versões antigas:** cifrar o arquivo inteiro como um único bloco com uma senha mestra (cenário C2), com nonce e tag sobre o conjunto. Assim nada além do tamanho total aparece, e apagar ou trocar uma entrada invalida a tag. O custo é perder a senha por entrada.
