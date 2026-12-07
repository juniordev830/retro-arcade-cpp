# Primeiro contato entre duas peças móveis

Uma cena de jogo pode mover duas hitboxes no mesmo quadro. A detecção deve
usar os deslocamentos de ambas, sem alterar a posição das peças.

## Critérios de aceitação

- Uma sobrecarga de `sweptContact` aceita dois deslocamentos para o mesmo
  quadro e encontra o primeiro contato, incluindo as bordas, em `[0, 1]`.
- Peças separadas com o mesmo deslocamento continuam separadas. Peças que
  já se tocam retornam zero, mesmo se depois se afastarem.
- A diferença entre deslocamentos finitos é calculada em `double`, inclusive
  quando ultrapassa o intervalo de `float`. Deslocamentos não finitos são
  rejeitados de ambos os lados.
- A chamada de três parâmetros continua tratando a segunda peça como fixa.
  O exemplo no console mostra separadamente os dois casos.
