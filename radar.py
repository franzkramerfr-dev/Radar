from machine import Pin, UART
import time

# 1. Configuração da UART2 para comunicação com o Arduino
# Pino RX2 (GPIO 16) recebe o fio que vem do divisor de tensão (TX do Arduino)
uart = UART(2, baudrate=9600, tx=17, rx=16)

# 2. Configuração dos pinos do LED RGB (Catodo Comum)
# Se o seu LED for Anodo Comum, mude os valores: 0 acende e 1 apaga
led_vermelho = Pin(21, Pin.OUT)
led_verde = Pin(22, Pin.OUT)
led_azul = Pin(23, Pin.OUT) # Não usado no radar, mas configurado

# Garante que o LED comece totalmente apagado
led_vermelho.value(0)
led_verde.value(0)
led_azul.value(0)

def atualizar_led(distancia):
    if distancia < 20 and distancia > 0:  # Obstáculo próximo (Menos de 20cm)
        led_vermelho.value(1)  # Acende Vermelho
        led_verde.value(0)     # Apaga Verde
    else:                          # Obstáculo distante ou sem obstáculo
        led_vermelho.value(0)  # Apaga Vermelho
        led_verde.value(1)     # Acende Verde

print("Aguardando dados do radar (Arduino)...")

while True:
    if uart.any():
        try:
            # Lê a linha enviada pelo Arduino e decodifica o texto
            linha = uart.readline().decode('utf-8').strip()
            
            # Verifica se a mensagem contém a vírgula separadora "distancia,angulo"
            if ',' in linha:
                dados = linha.split(',')
                distancia = int(dados[0])
                angulo = int(dados[1])
                
                # Mostra os valores no Shell do Thonny para você acompanhar
                print("Ângulo: {}° | Distância: {} cm".format(angulo, distancia))
                
                # Atualiza a cor do LED RGB com base na distância recebida
                atualizar_led(distancia)
                
        except Exception as e:
            # Ignora erros caso chegue algum caractere corrompido na serial
            pass
            
    # Pequena pausa para não sobrecarregar o processador do ESP32
    time.sleep_ms(15)