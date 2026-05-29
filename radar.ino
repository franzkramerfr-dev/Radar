#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const int trigPin = 7;
const int echoPin = 6;
const int buzzerPin = 10;
Servo meuServo;

// Variáveis para controlar o tempo do bipe sem travar o servo
unsigned long tempoAnteriorBuzzer = 0;
bool estadoBuzzer = false;

void setup() {
  Serial.begin(9600);
  
  lcd.init();
  lcd.backlight();
  
  lcd.setCursor(0, 0);
  lcd.print("  SISTEMA RADAR ");
  lcd.setCursor(0, 1);
  lcd.print(" INTERVALO BIIP ");
  
  meuServo.attach(9);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  
  delay(1500);
  lcd.clear();
}

long lerDistancia() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  long duracao = pulseIn(echoPin, HIGH);
  long distancia = duracao * 0.034 / 2;
  return distancia;
}

// Nova lógica de Bipe de Detecção Intermitente
void gerenciarSomBuzzer(long distancia) {
  unsigned long tempoAtual = millis();

  // Caso 1: Fora de alcance ou erro de leitura (0 cm) -> Silêncio
  if (distancia <= 0 || distancia > 50) {
    noTone(buzzerPin);
    estadoBuzzer = false;
    return;
  } 
  
  // Caso 2: CRÍTICO (Menos de 20 cm) -> Bipe contínuo e agudo (Tom de parada)
  if (distancia < 20) {
    tone(buzzerPin, 1200); // Som bem agudo de alerta fixo
    return;
  } 

  // Caso 3: APROXIMAÇÃO (Entre 20 cm e 50 cm) -> Bipes intermitentes
  // map() define o intervalo entre os bipes: 
  // Perto (20cm) = intervalo curto (80ms) -> bipa rápido
  // Longe (50cm) = intervalo longo (500ms) -> bipa lento
  int intervaloBipe = map(distancia, 20, 50, 80, 500);
  int duracaoBipe = 40; // Tempo que o som fica ligado em cada bipe

  if (tempoAtual - tempoAnteriorBuzzer >= (unsigned long)intervaloBipe) {
    tempoAnteriorBuzzer = tempoAtual;
    
    // Inverte o estado do buzzer para criar o efeito "liga/desliga"
    estadoBuzzer = !estadoBuzzer;
    
    if (estadoBuzzer) {
      tone(buzzerPin, 900); // Emite o bipe de detecção
    } else {
      noTone(buzzerPin);    // Faz a pausa silenciosa
    }
  }
}

void processarDados(long distancia, int angulo) {
  // 1. Executa o bipe temporizado
  gerenciarSomBuzzer(distancia);

  // 2. Atualiza o LCD
  lcd.setCursor(0, 0);
  lcd.print("Angulo: ");
  lcd.print(angulo);
  lcd.print("    ");

  lcd.setCursor(0, 1);
  if (distancia > 0 && distancia < 400) {
    lcd.print("Dist: ");
    lcd.print(distancia);
    lcd.print(" cm    ");
    
    if (distancia < 20) {
      lcd.setCursor(11, 0);
      lcd.print("STOP ");
    } else {
      lcd.setCursor(11, 0);
      lcd.print("OK   ");
    }
  } else {
    lcd.print("Dist: Fora Alcance");
  }

  // 3. Envia para o ESP32
  Serial.print(distancia);
  Serial.print(",");
  Serial.println(angulo);
}

void loop() {
  for (int angulo = 0; angulo <= 180; angulo += 2) {
    meuServo.write(angulo);
    delay(35); 
    long dist = lerDistancia();
    processarDados(dist, angulo);
  }
  
  for (int angulo = 180; angulo >= 0; angulo -= 2) {
    meuServo.write(angulo);
    delay(35);
    long dist = lerDistancia();
    processarDados(dist, angulo);
  }
}