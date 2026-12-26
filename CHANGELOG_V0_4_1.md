# ASTRA ZT TID Bridge — V0.4.1 REAL / BSS138

- Mantém Android/BLE/renderer da V0.4.0 MOCK já validada.
- Troca somente o backend do TID por comunicação física em D0/D1/D2.
- Interface elétrica pensada para conversor MOSFET BSS138 de 4 canais.
- Todas as linhas trabalham em semântica open-drain: LOW = OUTPUT LOW; HIGH = INPUT/release.
- Timings e sequência baseados na BibliotecaTID-2016-jun-09.
- Endereço do TID 10 caracteres: 0x9B.
- Refresh físico contínuo independente do marquee de 220 ms.
- Timeouts adicionados somente para impedir travamento eterno se o TID estiver desconectado.
- AA/Date Switch continua externo via REMOTE do rádio; relé ainda desabilitado.
- STATUS ganhou TIDHEALTH, TIDOK, TIDFAIL e TIDERR.
