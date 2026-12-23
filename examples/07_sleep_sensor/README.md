# 07_sleep_sensor

Um sensor a bateria: acorda, mede, grava, publica e volta ao sono profundo. Usa a temperatura
interna do chip.

**Você precisa de:** uma **ESP32-S3 DevKitC-1 N16R8**, nada ligado nela, e uma rede Wi-Fi de
2,4 GHz.

## O ciclo

Cada despertar é um boot novo:

1. O `begin()` conecta ao Wi-Fi. A partir do segundo ciclo, tenta primeiro o último ponto de
   acesso, sem procurar redes.
2. A leitura vai para `log.csv`, com data e hora, e para o tópico `sensor`.
3. A placa fica acordada por `awake_ms` (8 s), para o TraceView conectar.
4. Dorme por `period_s` (60 s).

## Passos

1. Gere a chave (`python tools/provision_key.py`, que pergunta as
   senhas E e L) e copie o `bally.key` para `examples/07_sleep_sensor/data/`.
2. Na mesma pasta, crie o `wifi.txt`, com uma rede por linha: `nome,senha`.
3. Grave:

   ```text
   pio run -d examples/07_sleep_sensor -t uploadfs
   pio run -d examples/07_sleep_sensor -t upload
   ```

4. No TraceView, adicione `tracekit-sleep` (TCP, `tracekit-sleep.local`, senha E). Ele conecta
   na próxima janela acordada.

## Falar com uma placa que dorme

- **Pelo terminal**, numa janela acordada: `btp -awake 10` mantém a placa acordada por 10
  minutos. `btp -awake 0` libera o sono.
- **Pelo botão BOOT:** um toque acorda e mede na hora. Segurado por uns 2 s enquanto acorda,
  mantém a placa acordada.

Faça isso antes de atualizar o firmware ou de abrir uma sessão longa.

## Comandos

| Comando | O que faz |
|---|---|
| `log -tail` | Mostra as 10 últimas leituras gravadas |
| `log -clear` | Apaga o arquivo de leituras |
| `btp -sleep` | Por que acordou e quantas vezes |
| `cfg -set period_s, 300` | Dorme 5 minutos entre as leituras |
| `cfg -set awake_ms, 15000` | Fica 15 s acordada em cada ciclo |
