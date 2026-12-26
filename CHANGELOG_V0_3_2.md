# ESP V0.3.2

- TID_SCROLL_INTERVAL_MS: 160 -> 220 ms.
- PAUSE passa a congelar o frame atual, sem escrever "PAUSE".
- O estado interno do marquee é preservado durante a pausa.
- PLAY da mesma faixa restaura o modo anterior e continua do ponto congelado.
- PAUSE→PLAY rápido continua protegido pela janela de 750 ms.
- Nova faixa continua entrando pela direita.
- TidBus físico segue desativado até os testes em bancada.
