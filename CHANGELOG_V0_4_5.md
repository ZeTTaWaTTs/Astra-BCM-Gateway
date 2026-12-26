# ASTRA ZT TID Bridge V0.4.5

- Adiciona `TID_BOOT_INTERVAL_MS` em `config.h`.
- `0` mantém o boot protocol-paced da V0.4.4 (máxima velocidade permitida pelo barramento).
- Valores maiores adicionam apenas atraso visual entre frames de boot já transmitidos com sucesso.
- Timings físicos do TID/BSS138 permanecem idênticos à V0.4.4.
- `TID_SCROLL_INTERVAL_MS` continua controlando somente o marquee de mídia.
