# ESP V0.3.1 — Media transition fix

Porta para o firmware real do XIAO a mesma correção do servidor PC.

- Mantém separadas a faixa realmente em marquee (`mediaLine_`) e a faixa
  recebida num PAUSE pendente (`pendingPauseLine_`).
- PAUSE→PLAY rápido da mesma faixa preserva o marquee atual.
- PAUSE com metadados da próxima faixa seguido de PLAY inicia corretamente
  um novo marquee.
- PLAY repetido da mesma faixa não reinicia o scroll.
- TidBus físico continua desativado até validação em bancada.
