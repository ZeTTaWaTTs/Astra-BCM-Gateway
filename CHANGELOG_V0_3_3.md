# ESP V0.3.3 — Link loss freeze

- Detecta a borda BLE CONNECTED -> DISCONNECTED.
- Se BLE era o transporte que controlou o TID por último, chama
  `TidRenderer::freezeOnLinkLoss()`.
- A animação para imediatamente, sem alterar o frame atual.
- Estado, fase e posição do marquee são preservados.
- Quando o Android reconectar e reenviar MEDIA|PLAY da mesma faixa,
  o renderer continua da posição preservada.
- O hook já marca onde futuramente entrarão:
  - relé AA OFF;
  - OE do TXS LOW / liberação do barramento;
  após a política de timeout que definirmos.
- USB não é interrompido só porque BLE caiu caso USB tenha sido a última
  origem de comandos.
