# Janela de contato de peças no arcade

- `sweptContactWindow` fornece as frações inclusivas de início e fim do
  contato de duas caixas durante o quadro, feitas para animações de peças.
  Sem contato retorna `std::nullopt`; toque isolado tem início igual ao fim.
- O intervalo fica em [0, 1]. Caixas já em contato podem sair no quadro;
  caixas em contato durante o quadro inteiro retornam [0, 1].
- A API atual de primeiro contato conserva resultado, validação e assinatura
  usando o mesmo cálculo. Nenhuma API muda as posições nem aplica resposta.
