# ESP V0.4.0 MOCK — ASTRA ZT

Base: ESP V0.3.3.

## Objetivo
Executar no XIAO toda a lógica final possível sem tocar no barramento físico do TID.

## Mudanças
- Projeto renomeado de ZTR para **ZT**.
- BLE: `ASTRA-ZT-TID`.
- Backend TID permanece `MOCK`; SCL/SDA/MRQ não são acionados.
- `TidBus` agora guarda o frame atual e uma revisão de frame.
- Cada alteração visível gera `TIDFRAME|<10 caracteres>` por Serial e BLE.
- O Android V0.4.0 usa esse retorno para mostrar um preview em tempo real.
- Boot termina em `ASTRA ZT`.
- Marquee continua em 220 ms, gap de 3 espaços e entrada pela direita.
- PAUSE continua congelando e PLAY do mesmo track continua da posição preservada.
- Nova lógica de AA emulada: `AA|OFF`, `AA|ON`, `AA|AUTO`.
- Em `AUTO`, AA lógico fica ON enquanto BLE está conectado e OFF ao perder o link.
- Relé físico permanece desabilitado por segurança.
- D3 fica reservado como candidato ao relé depois da retirada definitiva do TXS.
