/*
	Gabriel Rocky Amorim Brito
    Joao Pedro Rodrigues Ferreira
	Marlon Vitor Souza
	Milton Nunes Souza de Carvalho
*/


// Pinos do circuito
const int potSaude = A0;
const int ldrLuz = A1;
const int botaoPrincipal = 2;

const int ledEstudou = 4;
const int ledNaoEst = 7;
const int ledSaude = 8;
const int buzzer = 12;
const int ledReacao = LED_BUILTIN;
const int ledFocoPwm = 9;

// Botoes da memoria: verde (esq), amarelo (meio), vermelho (dir)
const int btnVerde = 5;
const int btnAmarelo = 6;
const int btnVermelho = 10;

enum Estado {
  ESPERA_HORARIO,
  REACAO_ESPERA,
  REACAO_AGORA,
  RITMO_PREPARO,
  RITMO_CONTANDO,
  MEMORIA_MOSTRA,
  MEMORIA_RESPOSTA,
  ESTUDANDO,
  DIA_FEITO
};

Estado estado = ESPERA_HORARIO;

// Debounce do botao principal
int estBotao = HIGH;
int ultBotao = HIGH;
unsigned long tDebBotao = 0;
const unsigned long debounceMs = 60;

// Debounce dos botoes da memoria
int estVerde = HIGH, ultVerde = HIGH;
unsigned long tDebVerde = 0;

int estAmarelo = HIGH, ultAmarelo = HIGH;
unsigned long tDebAmarelo = 0;

int estVermelho = HIGH, ultVermelho = HIGH;
unsigned long tDebVermelho = 0;

// Leituras tratadas
int bpm = 75;
int luzPct = 80;
bool saudeOk = true;
bool estudouHoje = false;

// Pontuacao e sequencia de dias
int streak = 0;
int pontos = 0;
unsigned long recordeReacao = 9999;
int brilhoPwm = 50;

// Tempos de teste no tinkercad
const unsigned long intervaloAviso = 15000;
const unsigned long metaEstudo = 20000;
unsigned long tUltimoAviso = 0;
unsigned long tempoEstudado = 0;

// Jogo de reacao
unsigned long tIniReacao = 0;
unsigned long esperaReacao = 0;
unsigned long tSinalReacao = 0;

// Jogo de contagem mental (3s a 10s)
unsigned long tIniPreparo = 0;
unsigned long tIniRitmo = 0;
const unsigned long tempoPreparo = 3000;
int alvoSeg = 3;
unsigned long alvoMs = 3000;

// Jogo da memoria (1=verde, 2=amarelo, 3=vermelho)
int c1 = 1, c2 = 2, c3 = 3;
int passoMostra = 1;
int passoResp = 1;
bool ledAceso = false;
unsigned long tPasso = 0;
const unsigned long tempoAceso = 450;
const unsigned long tempoApagado = 250;

void setup() {
  Serial.begin(9600);

  pinMode(botaoPrincipal, INPUT_PULLUP);
  pinMode(btnVerde, INPUT_PULLUP);
  pinMode(btnAmarelo, INPUT_PULLUP);
  pinMode(btnVermelho, INPUT_PULLUP);

  pinMode(ledEstudou, OUTPUT);
  pinMode(ledNaoEst, OUTPUT);
  pinMode(ledSaude, OUTPUT);
  pinMode(buzzer, OUTPUT);
  pinMode(ledReacao, OUTPUT);
  pinMode(ledFocoPwm, OUTPUT);

  digitalWrite(ledReacao, LOW);
  apagarLeds();

  randomSeed(analogRead(A2));

  Serial.println("Sistema de estudos iniciado.");
  Serial.println("Aperte o botao principal para comecar.");
}

void loop() {
  lerSensores();
  bool clique = leuClique(botaoPrincipal, estBotao, ultBotao, tDebBotao);
  int corClique = lerBotaoMemoria();

  switch (estado) {
    case ESPERA_HORARIO:
      tratarEsperaHorario(clique);
      break;
    case REACAO_ESPERA:
      tratarReacaoEspera(clique);
      break;
    case REACAO_AGORA:
      tratarReacaoAgora(clique);
      break;
    case RITMO_PREPARO:
      tratarPreparoRitmo(clique);
      break;
    case RITMO_CONTANDO:
      tratarRitmoContando(clique);
      break;
    case MEMORIA_MOSTRA:
      tratarMemoriaMostra();
      break;
    case MEMORIA_RESPOSTA:
      tratarMemoriaResposta(corClique);
      break;
    case ESTUDANDO:
      tratarEstudando(clique);
      break;
    case DIA_FEITO:
      tratarDiaFeito(clique);
      break;
  }

  atualizarLeds();
}

void lerSensores() {
  long somaPot = 0;
  long somaLdr = 0;
  const int n = 4;

  for (int i = 0; i < n; i++) {
    somaPot += analogRead(potSaude);
    somaLdr += analogRead(ldrLuz);
  }

  bpm = map(somaPot / n, 0, 1023, 50, 140);
  luzPct = map(somaLdr / n, 0, 1023, 0, 100);

  bool saudeAntes = saudeOk;
  saudeOk = (bpm >= 55 && bpm <= 115);

  if (!saudeOk && saudeAntes) {
    Serial.print("Aviso de saude - BPM: ");
    Serial.println(bpm);
    bipe(300);
  }
}

bool leuClique(int pino, int &est, int &ult, unsigned long &tDeb) {
  int leitura = digitalRead(pino);
  bool apertou = false;

  if (leitura != ult) {
    tDeb = millis();
  }

  if ((millis() - tDeb) > debounceMs) {
    if (leitura != est) {
      est = leitura;
      if (est == LOW) {
        apertou = true;
      }
    }
  }

  ult = leitura;
  return apertou;
}

int lerBotaoMemoria() {
  if (leuClique(btnVerde, estVerde, ultVerde, tDebVerde)) return 1;
  if (leuClique(btnAmarelo, estAmarelo, ultAmarelo, tDebAmarelo)) return 2;
  if (leuClique(btnVermelho, estVermelho, ultVermelho, tDebVermelho)) return 3;
  return 0;
}

void tratarEsperaHorario(bool clique) {
  if (millis() - tUltimoAviso >= intervaloAviso) {
    tUltimoAviso = millis();
    Serial.println("\nHora de estudar! Aperte o botao principal.");
    bipe(120);
  }

  if (clique) {
    if (!saudeOk) {
      Serial.println("Atencao: BPM fora da faixa normal.");
    }
    if (luzPct < 30) {
      Serial.print("Pouca luz no ambiente: ");
      Serial.print(luzPct);
      Serial.println("%");
    }

    Serial.println("\n[Tempo de Reacao] Espere o LED do Arduino acender.");
    digitalWrite(ledReacao, LOW);
    tIniReacao = millis();
    esperaReacao = random(2000, 5000);
    estado = REACAO_ESPERA;
  }
}

void tratarReacaoEspera(bool clique) {
  if (clique) {
    Serial.println("Cedo demais! Esperando de novo...");
    bipe(250);
    tIniReacao = millis();
    esperaReacao = random(2000, 5000);
    return;
  }

  if (millis() - tIniReacao >= esperaReacao) {
    digitalWrite(ledReacao, HIGH);
    Serial.println("AGORA! Aperte o botao!");
    bipe(80);
    tSinalReacao = millis();
    estado = REACAO_AGORA;
  }
}

void tratarReacaoAgora(bool clique) {
  if (clique) {
    unsigned long resp = millis() - tSinalReacao;
    digitalWrite(ledReacao, LOW);

    Serial.print("Reacao: ");
    Serial.print(resp);
    Serial.println(" ms");

    if (resp < recordeReacao) {
      recordeReacao = resp;
      Serial.println("Novo recorde!");
    }

    int ganho = 30;
    if (resp <= 350) ganho = 100;
    else if (resp <= 600) ganho = 60;

    pontos += ganho;
    brilhoPwm = constrain(map(ganho, 30, 100, 80, 255), 0, 255);

    alvoSeg = random(3, 11);
    alvoMs = (unsigned long)alvoSeg * 1000UL;

    Serial.println("\n[Contagem Mental]");
    Serial.print("Conte ");
    Serial.print(alvoSeg);
    Serial.println(" segundos. Comeca em 3 segundos...");
    tIniPreparo = millis();
    estado = RITMO_PREPARO;
  }
}

void tratarPreparoRitmo(bool clique) {
  if (clique) {
    Serial.println("Ainda nao comecou, aguarde o aviso.");
    return;
  }

  if (millis() - tIniPreparo >= tempoPreparo) {
    bipe(100);
    Serial.print("Pode contar! Alvo: ");
    Serial.print(alvoSeg);
    Serial.println("s");
    tIniRitmo = millis();
    estado = RITMO_CONTANDO;
  }
}

void tratarRitmoContando(bool clique) {
  if (clique) {
    unsigned long agora = millis();
    unsigned long decorrido = agora - tIniRitmo;
    unsigned long erro;

    if (decorrido >= alvoMs) {
      erro = decorrido - alvoMs;
    } else {
      erro = alvoMs - decorrido;
      Serial.print("Apertou antes do tempo! Passaram ");
      Serial.print(decorrido / 1000);
      Serial.print("s de ");
      Serial.print(alvoSeg);
      Serial.println("s.");
    }

    Serial.print("Alvo: ");
    Serial.print(alvoSeg);
    Serial.print("s | Seu tempo: ");
    Serial.print(decorrido);
    Serial.print(" ms | Erro: ");
    Serial.print(erro);
    Serial.println(" ms");

    unsigned long erroLimitado = erro;
    if (erroLimitado > 1500) {
      erroLimitado = 1500;
    }

    int ganho = map((int)erroLimitado, 0, 1500, 100, 10);
    pontos += ganho;
    brilhoPwm = constrain((brilhoPwm + map(ganho, 10, 100, 80, 255)) / 2, 0, 255);

    Serial.print("Pontos: ");
    Serial.println(pontos);

    iniciarMemoria();
  }
}

void iniciarMemoria() {
  c1 = random(1, 4);
  c2 = random(1, 4);
  c3 = random(1, 4);

  Serial.println("\n[Memoria] Esq=Verde | Meio=Amarelo | Dir=Vermelho");
  mostraPassoSerial(1, c1);
  mostraPassoSerial(2, c2);
  mostraPassoSerial(3, c3);

  apagarLeds();
  passoMostra = 1;
  ledAceso = false;
  tPasso = millis();
  estado = MEMORIA_MOSTRA;
}

void mostraPassoSerial(int num, int cor) {
  Serial.print("Passo ");
  Serial.print(num);
  Serial.print(": ");
  if (cor == 1) Serial.println("Verde");
  else if (cor == 2) Serial.println("Amarelo");
  else Serial.println("Vermelho");
}

int corDaVez() {
  if (passoMostra == 1) return c1;
  if (passoMostra == 2) return c2;
  if (passoMostra == 3) return c3;
  return 0;
}

int corEsperada() {
  if (passoResp == 1) return c1;
  if (passoResp == 2) return c2;
  if (passoResp == 3) return c3;
  return 0;
}

void acendeCor(int cor) {
  apagarLeds();
  if (cor == 1) {
    digitalWrite(ledEstudou, HIGH);
    bipe(150);
  } else if (cor == 2) {
    digitalWrite(ledSaude, HIGH);
    bipe(150);
  } else if (cor == 3) {
    digitalWrite(ledNaoEst, HIGH);
    bipe(150);
  }
}

void tratarMemoriaMostra() {
  unsigned long agora = millis();

  if (!ledAceso) {
    if (agora - tPasso >= tempoApagado) {
      if (passoMostra <= 3) {
        acendeCor(corDaVez());
        ledAceso = true;
        tPasso = agora;
      } else {
        apagarLeds();
        passoResp = 1;
        Serial.println("Sua vez de repetir a sequencia!");
        estado = MEMORIA_RESPOSTA;
      }
    }
  } else {
    if (agora - tPasso >= tempoAceso) {
      apagarLeds();
      ledAceso = false;
      passoMostra++;
      tPasso = agora;
    }
  }
}

void tratarMemoriaResposta(int corClique) {
  if (corClique == 0) return;

  acendeCor(corClique);

  if (corClique == corEsperada()) {
    Serial.print("Acerto no passo ");
    Serial.println(passoResp);
    passoResp++;

    if (passoResp > 3) {
      apagarLeds();
      pontos += 100;
      brilhoPwm = constrain(brilhoPwm + 25, 0, 255);
      Serial.println("Mandou bem! +100 pts");
      comecarEstudo();
    }
  } else {
    apagarLeds();
    bipe(300);
    pontos += 20;
    Serial.println("Errou a sequencia. +20 pts");
    comecarEstudo();
  }
}

void apagarLeds() {
  digitalWrite(ledEstudou, LOW);
  digitalWrite(ledSaude, LOW);
  digitalWrite(ledNaoEst, LOW);
}

void comecarEstudo() {
  Serial.println("\nEstudando agora...");
  tempoEstudado = 0;
  estado = ESTUDANDO;
}

void tratarEstudando(bool clique) {
  if (clique) {
    Serial.println("Sessao pausada.");
    estado = ESPERA_HORARIO;
    return;
  }

  static unsigned long tTick = 0;
  if (millis() - tTick >= 1000) {
    tTick = millis();
    tempoEstudado += 1000;
    if (tempoEstudado % 5000 == 0 || tempoEstudado >= metaEstudo) {
      Serial.print("Tempo: ");
      Serial.print(tempoEstudado / 1000);
      Serial.print("/");
      Serial.println(metaEstudo / 1000);
    }
  }

  if (tempoEstudado >= metaEstudo) {
    estudouHoje = true;
    streak++;
    pontos += 150;
    bipe(150);

    Serial.println("\nMeta do dia concluida!");
    Serial.print("Streak: ");
    Serial.println(streak);
    Serial.print("Pontos: ");
    Serial.println(pontos);
    Serial.print("Melhor reacao: ");
    Serial.print(recordeReacao);
    Serial.println(" ms");

    estado = DIA_FEITO;
  }
}

void tratarDiaFeito(bool clique) {
  if (clique) {
    estudouHoje = false;
    Serial.println("\nProximo dia...");
    estado = ESPERA_HORARIO;
  }
}

void atualizarLeds() {
  bool noJogoMemoria = (estado == MEMORIA_MOSTRA || estado == MEMORIA_RESPOSTA);

  if (!noJogoMemoria) {
    digitalWrite(ledSaude, saudeOk ? LOW : HIGH);

    if (estudouHoje) {
      digitalWrite(ledEstudou, HIGH);
      digitalWrite(ledNaoEst, LOW);
    } else {
      digitalWrite(ledEstudou, LOW);
      digitalWrite(ledNaoEst, HIGH);
    }
  }

  if (estado == REACAO_AGORA) {
    analogWrite(ledFocoPwm, 255);
  } else {
    analogWrite(ledFocoPwm, brilhoPwm);
  }
}

void bipe(int ms) {
  tone(buzzer, 1000, ms);
}