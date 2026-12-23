# 02_weather_station

Uma estação meteorológica com sensores simulados, por Wi-Fi (TCP): campos ligados a variáveis
e um tópico de texto.

**Você precisa de:** uma placa ESP32-S3 e uma rede Wi-Fi de 2,4 GHz, a mesma do PC.

> **Atenção:** este exemplo liga `CONFIG_TRACEKIT_INSECURE_CLEARTEXT_RADIO` no
> `sdkconfig.defaults`, para funcionar **sem chave e sem criptografia** numa rede de bancada.
> Num dispositivo real, remova essa linha e provisione uma chave
> ([Segurança](../../README.md#segurança)).

## Passos

1. Escreva o nome e a senha da sua rede em `main/btp/btp_device.h`, no campo `.wifi`.
   Não envie essa alteração para o repositório.
2. Grave:

   ```text
   pio run -d examples/02_weather_station -t upload
   ```

3. No TraceView, adicione `estacao-quintal` (TCP, automático). Ele é encontrado como
   `estacao-quintal.local`.
4. Adicione um gráfico com o tópico `weather` e um Text Board com o tópico `status`.
5. No terminal: `weather -now`.

## O que olhar no código

| Arquivo | Conteúdo |
|---|---|
| `main/btp/btp_device.h` | Rede Wi-Fi, preset de memória e uma linha extra no cartão do dispositivo (`source_info`) |
| `main/btp/btp_topics.cpp` | Campos ligados a variáveis, com unidade e faixa; tópico de texto |
| `main/main.cpp` | A aplicação só atualiza as variáveis; a biblioteca publica |

## Se algo der errado

- **Não aparece no TraceView:** o nome `.local` depende de mDNS, que algumas redes bloqueiam.
  Use o IP que aparece no log.
- **Não conecta ao Wi-Fi:** o log diz o motivo (rede não encontrada, senha errada).
