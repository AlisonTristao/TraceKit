# 03_relay_actuator

Comandos que agem no hardware: um relé (bomba de jardim) controlado pelo terminal. O
dispositivo inteiro é uma classe, `tracekit::App`.

**Você precisa de:** uma placa ESP32-S3 e, se quiser, um módulo de relé ou um LED com resistor
no **GPIO 2**. Sem nada ligado o exemplo também funciona.

> Use um **módulo** de relé, com transistor. A bobina de um relé solto puxa mais corrente do
> que o GPIO suporta.

## Passos

1. Grave:

   ```text
   pio run -d examples/03_relay_actuator -t upload
   ```

2. Conecte a porta USB nativa ao PC e adicione `bomba-jardim` no TraceView (Serial,
   automático, sem chave).
3. Adicione um gráfico com o tópico `relay`.
4. No terminal:

   ```text
   relay -set 1
   relay -get
   relay -set 0
   ```

O gráfico muda na hora do comando, sem esperar a próxima amostra, e cada troca aparece no
painel de log.

## O que olhar no código

| Arquivo | Conteúdo |
|---|---|
| `main/garden_pump.h` | A classe `App`: configuração, comandos e tópico; `publish()` por evento e `tracekit::log()` |
| `main/relay.cpp` | O acesso ao GPIO, sem nada da TraceKit. O pino é `kRelayPin` |
