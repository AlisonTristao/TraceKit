# 04_ble_secure

Bluetooth LE cifrado com a chave do dispositivo.

**Você precisa de:** uma placa ESP32-S3, um PC com Bluetooth LE e Python 3.

## Passos

1. Gere a chave. O script pergunta as duas senhas, E e L:

   ```text
   python tools/provision_key.py
   ```

2. Copie o `bally.key` gerado para `examples/04_ble_secure/data/`.
3. Grave os arquivos e depois o firmware:

   ```text
   pio run -d examples/04_ble_secure -t uploadfs
   pio run -d examples/04_ble_secure -t upload
   ```

4. No TraceView, adicione `sensor-ble` (Bluetooth, automático) com a **mesma senha E**.
5. Adicione um gráfico com o tópico `wave` (seno e cosseno a 20 Hz). No terminal: `demo -uptime`.

No primeiro boot a chave vai para o NVS e o arquivo passa a se chamar `bally.key.imported`.
Não é preciso repetir o `uploadfs` a cada gravação.

## O que olhar no código

| Arquivo | Conteúdo |
|---|---|
| `main/btp/btp_device.h` | Só muda o link: `tracekit::Link::Ble` |
| `sdkconfig.defaults` | NimBLE ligado e MTU de 517 |

## Se algo der errado

- **O dispositivo não anuncia por BLE:** sem chave ele recusa o rádio e volta para o Serial.
  Confira com `btp -key` e `btp -status`.
- **Conecta e cai:** a senha E do TraceView é diferente da usada no `provision_key.py`.
