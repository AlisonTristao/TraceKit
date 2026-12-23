# 05_espnow_dongle

ESP-NOW (rádio do ESP32, sem roteador) através do `bally_dongle` ligado ao PC.

**Você precisa de:** uma placa ESP32-S3 e um `bally_dongle` já provisionado.

As duas senhas têm papéis diferentes:

| Senha | Entre quem | Valor |
|---|---|---|
| **L** | dongle e dispositivo | a mesma em todos os dispositivos do dongle |
| **E** | TraceView e dispositivo | a deste dispositivo |

## Passos

1. Gere a chave (o script pergunta as duas senhas), com a **mesma senha L do dongle**, e copie o `bally.key` para
   `examples/05_espnow_dongle/data/`:

   ```text
   python tools/provision_key.py
   ```

2. Em `main/btp/btp_device.h`, troque `peer_mac` e `channel` pelos do seu dongle. Os valores
   que estão lá são só um exemplo.
3. Grave os arquivos e depois o firmware:

   ```text
   pio run -d examples/05_espnow_dongle -t uploadfs
   pio run -d examples/05_espnow_dongle -t upload
   ```

4. No TraceView, conecte o dongle: `sensor-radio` aparece através dele (hub).
5. Adicione um gráfico com o tópico `wave`. No terminal do dispositivo: `demo -uptime`.

## Se algo der errado

- **Não aparece no hub:** confira o canal (tem de ser igual ao do dongle), o MAC e a senha L.
- **Aparece, mas não abre a sessão:** a senha E do TraceView é diferente da do `bally.key`.
