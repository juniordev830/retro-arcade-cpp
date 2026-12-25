# Retro Arcade — C++ Core

**Navegação** · [Requisitos](#requisitos) · [Compilar e executar](#compilar-e-executar) · [Testes](#testes) · [Código e estudo](docs/ENGENHARIA_REVERSA.md)

Exercício em C++17 que explora operações vetoriais 2D, atualização de posição de entidades usando velocidade e delta time, e colisão entre hitboxes retangulares.

> O código atual é um exemplo de núcleo de simulação em console; ainda não é uma engine gráfica completa nem implementa um sistema ECS.

## Requisitos

- Compilador C++ com suporte a C++17 (por exemplo, GCC ou Clang)

## Compilar e executar

Linux/macOS:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o arcade_engine
./arcade_engine
```

Windows com MinGW:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o arcade_engine.exe
.\arcade_engine.exe
```

### O que conferir na primeira execução

O programa executa uma demonstração determinística e encerra; não abre uma
janela nem espera comandos. Use estes trechos da saída como referência:

```text
Ship overlaps asteroid: yes
Initial position: (100, 100)
Updated position (0.16s dt): (108, 96.8)
First moving tile contact (frame fraction): 0.4
Two moving tiles meet (frame fraction): 0.5
Tile highlight window (frame fractions): 0.4 to 0.6
```

A primeira linha mede sobreposição na posição inicial, não depois da
atualização. A posição seguinte resulta de somar a velocidade `(50, -20)`
multiplicada por 0,16 s. Já os três valores do exemplo de colisão são
frações de um quadro, não segundos: a última linha indica que o destaque
pode ficar ativo dos 40% aos 60% do quadro, incluindo as duas bordas.
Esses exemplos usam peças fictícias e não simulam resposta à colisão.

## Testes

Os testes cobrem soma e magnitude vetorial (incluindo valores grandes que podem causar overflow intermediário), atualização de posição, rejeição de delta time inválido, prevenção de overflow e colisões AABB: sobreposição, contato pelas bordas, separação, contenção de pontos, limites extremos e entradas inválidas.

Linux/macOS:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic tests/test_core.cpp -o test_core
./test_core
```

## Integração contínua

O GitHub Actions compila o exemplo e a suíte de regressão com avisos tratados como erros e executa ambos em pushes para `main` e em pull requests.

## Conceitos implementados

- Tipo `Vector2` com soma, subtração, magnitude, distância e normalização. A normalização retorna o vetor zero para entrada zero e rejeita componentes NaN/infinito com `std::invalid_argument`; valores finitos grandes e subnormais são tratados com intermediário de precisão dupla.
- Entidade com posição e velocidade.
- Atualização de posição usando delta time.
- Hitboxes `AABB2` para detectar sobreposição e verificar se um ponto está dentro de um retângulo.
- Limites de colisão com centro finito e semiextensões não negativas.
- Validação de entradas não finitas e prevenção de overflow na posição final.
  O [cálculo intermediário](docs/specs/posicao-com-intermediario-amplo.md) usa precisão mais ampla antes de gravar as coordenadas.
- Demonstração no terminal.

## Colisão contínua

`sweptContact(moving, displacement, target)` encontra o primeiro contato
entre duas hitboxes de um jogo durante o deslocamento de um quadro. O alvo
permanece fixo. O retorno é uma fração de `0` a `1` (contato inicial e final,
respectivamente) ou `std::nullopt` se não houver contato. Bordas e cantos
contam como contato. O exemplo no terminal mostra uma peça rápida que
cruza outra a `0.4` do quadro, embora não a toque no início nem no fim.

Quando as duas peças se movem no mesmo quadro, use
`sweptContact(moving, displacement, target, targetDisplacement)`. O exemplo
também mostra duas peças que se encontram a `0.5` do quadro.
Veja os [critérios da sobrecarga](docs/specs/contato-duas-hitboxes-em-movimento.md).

Para animar o destaque de peças durante todo o contato, use
`sweptContactWindow(...)` com os mesmos argumentos. O retorno contém início
e fim inclusivos (`enter` e `leave`) na fração do quadro. Tocadas isoladas
têm início igual ao fim. A [especificação](docs/specs/janela-de-contato.md)
detalha os limites e a compatibilidade da consulta de primeiro contato.

A função não muda nenhuma posição e não calcula resposta física, rotação
ou deformação. Deslocamentos não finitos e caixas inválidas são rejeitados.

## Organização

- `core.hpp`: tipos reutilizáveis `Vector2` e `Entity`, independentes do executável.
- `collision.hpp`: colisão 2D discreta e contínua por retângulos alinhados aos eixos.
- `main.cpp`: demonstração no terminal.
- `tests/test_core.cpp`: testes que incluem diretamente o núcleo.

<!-- mapa-arquitetura: referencia-2026-12-17 -->
## Mapa de arquitetura

```mermaid
flowchart TD
    subgraph MAPA["Fluxo do projeto"]
      subgraph front["Consumidores"]
        Demo("Demo no terminal<br/>main.cpp")
        Testes("Testes de regressão<br/>tests/test_core.cpp")
      end
      subgraph dominio["Biblioteca C++17"]
        Colisao("Hitboxes e contato contínuo<br/>collision.hpp")
        Movimento("Vetores, normalização e posição<br/>core.hpp")
      end
      Demo -->|demonstra contato| Colisao
      Demo -->|atualiza entidade| Movimento
      Testes -->|verificam AABB e janelas| Colisao
      Testes -->|verificam vetores e atualização| Movimento
      Colisao -->|utiliza Vector2| Movimento
    end
  class Demo entrada
  class Colisao,Movimento regras
  class Testes teste
  classDef entrada fill:#dceafb,stroke:#456d91,color:#122337
  classDef regras fill:#dfefe5,stroke:#41715a,color:#153224
  classDef teste fill:#f5e9d4,stroke:#80663d,color:#332710
    style MAPA fill:#e4e8fb,stroke:#9b8cba,color:#232642
    style front fill:#eef3ff,stroke:#8b80ad,color:#222440
    style dominio fill:#e9f4ef,stroke:#8b80ad,color:#222440
```

A [demonstração](main.cpp) usa o [núcleo de movimento](core.hpp) e as [regras de colisão](collision.hpp), verificados em [testes de regressão](tests/test_core.cpp). O código calcula contato, mas não aplica resposta física e não abre uma janela.

## Próximas melhorias

- Expandir os testes para limites adicionais de vetores e cenários extremos de atualização.
- Adicionar CMake quando o projeto crescer.
- Introduzir renderização somente quando houver uma biblioteca gráfica definida.

Projeto de aprendizagem em evolução.

## Validação e manutenção

Consulte o [guia técnico de validação](docs/GUIA_DE_VALIDACAO.md) antes de alterar o código: ele reúne os comandos, casos de regressão e limites atuais do projeto.

## Código e roteiro de estudo

Qual resultado o teste deve esperar ao encostar apenas nas bordas de duas caixas? O [guia de engenharia reversa](docs/ENGENHARIA_REVERSA.md) reúne o mapa dos módulos e uma pergunta técnica baseada no projeto.

Mantido por [João Junior](https://github.com/juniordev830).

## Distribuição local

Este é um núcleo educacional de console, não um jogo gráfico completo.
Não existem dependências de terceiros além da biblioteca padrão C++17.
Nenhuma licença autoral explícita foi encontrada; autorização de redistribuição
deve ser definida pelo proprietário antes de comercializar o código.
Um snapshot reproduzível da revisão pode ser gerado com:

```bash
git archive --format=tar.gz --prefix=retro-arcade-cpp/ HEAD > retro-arcade-cpp.tar.gz
sha256sum retro-arcade-cpp.tar.gz
```

O CI compila e executa a demonstração e os testes a partir da árvore original
e do snapshot extraído, verificando dois arquivos gerados do mesmo commit.
O pacote é de fontes: não inclui executáveis, ativos externos nem dependências.
