# 🤖 Robô móvel com ESP32 clássico

Firmware para controlar duas rodas por Wi‑Fi usando micro‑ROS e ler a distância com um sensor ultrassônico NewPing.

## 🔌 Ligações

### Motores — ponte H

| Motor | IN1 | IN2 |
|---|---:|---:|
| Esquerdo | GPIO 26 | GPIO 25 |
| Direito | GPIO 27 | GPIO 14 |

### Sensor ultrassônico

| Sinal | GPIO |
|---|---:|
| TRIG | GPIO 33 |
| ECHO | GPIO 32 |

O sensor é somente de leitura e não interfere no controle dos motores.

> ⚠️ Não ligue motores diretamente ao ESP32. Use uma ponte H e conecte o GND da fonte dos motores ao GND do ESP32. Se o sensor operar com 5 V, proteja o GPIO 32 com divisor de tensão ou conversor de nível.

## 📡 Wi‑Fi e micro‑ROS

Abra na Arduino IDE:

```text
firmware/esp32_ros_led_topic/esp32_ros_led_topic.ino
```

Antes do upload, confira estas configurações no início do arquivo:

```cpp
char wifi_ssid[] = "NOME_DA_REDE_2G4";
char wifi_password[] = "SENHA_DA_REDE";
char agent_ip[] = "IP_DO_COMPUTADOR";
const uint32_t agent_port = 8888;
```

O ESP32 e o computador precisam estar na mesma rede Wi‑Fi de 2,4 GHz. O IP do computador pode ser descoberto com:

```bash
hostname -I
```

Inicie o Agent UDP no computador:

```bash
ros2 run micro_ros_agent micro_ros_agent udp4 --port 8888 -v4
```

## 🕹️ Controle das rodas

O firmware assina:

```text
/cmd_vel  geometry_msgs/msg/Twist
```

Para curva em arco:

- direita: roda esquerda para frente e roda direita parada;
- esquerda: roda direita para frente e roda esquerda parada.

Os motores param automaticamente depois de 800 ms sem receber um novo comando.

## 📏 Leitura da distância

O firmware publica a distância em centímetros em:

```text
/ultrasonic/distance_cm  std_msgs/msg/Float32
```

Para visualizar no ROS 2:

```bash
ros2 topic echo /ultrasonic/distance_cm std_msgs/msg/Float32
```

O valor `0.0` indica que não houve eco dentro do alcance configurado.

## 🧰 Configuração da Arduino IDE

- Placa: **ESP32 Dev Module**
- Upload Speed: `115200`
- Monitor Serial: `115200 baud`
- Biblioteca: **NewPing**
- Biblioteca: **micro_ros_arduino**

Durante o upload, feche o Monitor Serial. Depois do upload, abra-o novamente para acompanhar as mensagens de Wi‑Fi, Agent e comandos.

## 🧪 Diagnóstico rápido

No Monitor Serial, o firmware deve informar:

```text
[WIFI] Conectado. IP=...
[WIFI] Transporte micro-ROS configurado.
[ROS] Node conectado e /cmd_vel pronto.
```

Se o Agent informar que a porta `8888` já está ocupada, não inicie uma segunda instância: já existe um Agent rodando.
