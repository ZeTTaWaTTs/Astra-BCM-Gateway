# ASTRA ZT — ESP V0.4.6 REAL BSS138 BOOT TUNABLE

## V0.4.6

A assinatura final do boot agora aparece centralizada no TID:

```text
| ASTRA ZT |
```

O campo continua tendo exatamente 10 caracteres. O barramento físico não foi alterado.


Esta versão parte da V0.4.1 que já exibiu conteúdo no TID físico. O barramento não foi alterado. Somente a velocidade visual e a animação de 10 colunas foram ajustadas.

- Boot: 10 colunas reais, 55 ms por frame.
- Marquee: 130 ms por avanço.
- BSS138 / protocolo físico: idêntico à V0.4.1.
- AA: ainda via REMOTE externo.

# ASTRA ZT — TID Bridge ESP V0.4.1 REAL / BSS138

Firmware para **Seeed Studio XIAO ESP32-S3**. É a continuação direta da V0.4.0 MOCK: Android, BLE, MediaSession, marquee, pause/resume e preview permanecem iguais; somente o `TidBus` agora é físico.

## Ligações

### XIAO -> BSS138
- 3V3 -> LV
- VBUS/5V -> HV
- GND -> GND
- D0/GPIO1 -> LV1 (SCL)
- D1/GPIO2 -> LV2 (SDA)
- D2/GPIO3 -> LV3 (MRQ)
- D3 fica livre nesta versão

### BSS138 -> chicote/TID
- HV1 -> SCL (fio externo vermelho)
- HV2 -> SDA (fio externo azul)
- HV3 -> MRQ (fio externo branco)
- GND -> GND carro/TID (fio externo preto)
- AA (fio externo verde) **não passa pelo conversor**; mantenha no REMOTE do rádio neste teste.

## Arduino IDE
- Board: `XIAO_ESP32S3`
- USB CDC On Boot: Enabled (recomendado)
- Monitor Serial: 115200

## Primeiro teste recomendado
Antes do firmware completo, grave o sketch `TID_BSS138_SMOKE_V0_1` incluído no kit de teste. Ele envia apenas `ASTRA ZT  ` continuamente e isola a camada elétrica.

## Diagnóstico
Com o firmware completo, envie `STATUS` por BLE/USB. Campos úteis:
- `TIDHEALTH=OK` quando há ciclos completos recentes
- `TIDOK=n`
- `TIDFAIL=n`
- `TIDERR=...`

## Importante
O BSS138 é usado como open-drain. O firmware nunca força HIGH nas linhas do barramento: HIGH é sempre `INPUT`/release.


## V0.4.4 — boot protocol-paced
A animação de inicialização não possui mais atraso visual próprio. Cada frame só é substituído depois que o `TidBus` registra uma transmissão física bem-sucedida. O marquee de música continua deliberadamente em 130 ms para leitura humana. Nenhum timing do protocolo TID foi reduzido.

### Ajuste único da velocidade do boot

Em `config.h`:

```cpp
#define TID_BOOT_INTERVAL_MS 0
```

- `0` = máximo possível; o próprio protocolo físico dita o ritmo.
- `20`, `50`, `100` etc. = adiciona esse atraso visual entre frames já transmitidos com sucesso.
- Isso **não altera** os `delayMicroseconds()` do protocolo TID.

O marquee de música continua separado em `TID_SCROLL_INTERVAL_MS`.



## V0.4.6 — prioridade BLE

Quando o BLE estiver conectado, o RX de comandos pelo USB CDC fica bloqueado. O USB continua servindo para alimentação e pode continuar exibindo logs; ele só volta a aceitar comandos quando o BLE desconecta. Isso impede que a USB da multimídia concorra com o transporte BLE ou monopolize o loop.

Configuração principal em `config.h`:

```cpp
#define TID_USB_COMMANDS_ENABLED 1
#define TID_USB_RX_WHEN_BLE_CONNECTED 0
```

Para desativar comandos USB totalmente, use `TID_USB_COMMANDS_ENABLED 0`.
