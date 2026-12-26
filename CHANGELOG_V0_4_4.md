# ASTRA ZT TID Bridge V0.4.4

## Mudança principal
- A animação de boot não usa mais delay visual artificial.
- Cada frame do boot só avança depois de pelo menos uma transmissão física TID bem-sucedida.
- Assim, a velocidade do efeito é limitada pelo próprio protocolo TID e pelo `TID_REFRESH_GAP_US`, não por um `TID_BOOT_FRAME_MS`.

## Mantido sem alteração
- Timings físicos do protocolo TID.
- Endereço 0x9B, paridade, handshake e sequência START/STOP.
- Backend BSS138 open-drain.
- Marquee de mídia em 130 ms para continuar legível.
- `ASTRA ZT` centralizado em 10 colunas: ` ASTRA ZT `.
