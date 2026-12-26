# V0.4.2 — FAST / 10 COLUNAS

- Mantém intacto o backend físico BSS138 que funcionou na V0.4.1.
- Corrige a animação de boot que usava no máximo 8 das 10 colunas do TID.
- Boot agora varre as 10 colunas completas.
- Boot: 150 ms/frame -> 55 ms/frame.
- Marquee: 220 ms/frame -> 130 ms/frame.
- Nenhuma alteração em endereço 0x9B, paridade, handshake, timings físicos SCL/SDA/MRQ ou BSS138.
- AA continua externo pelo REMOTE; relé físico segue desabilitado.
