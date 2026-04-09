// Votrax SC-01A driver for SparkFun Pro Micro (ATmega32U4 @ 16 MHz)
//
//  Pro Micro                Votrax SC-01A (22-pin DIP)
//
//                Vcc  Vp  1 ─┐▔▔**▔▔┐─ 22  A0   [audio out]
//              [D16] I2  2 ──┤       ├── 21  AF
//              [D14] I1  3 ──┤       ├── 20  CB
//                    NC  4 ──┤       ├── 19  NC
//                   TP3  5 ──┤       ├── 18  Vg   Gnd
//                   TP2  6 ──┤       ├── 17  TP1
//               [D8] STB 7 ──┤       ├── 16  MCRC Gnd
//              [D10] A/R 8 ──┤       ├── 15  MCX  [D9  ~727 kHz]
//               [D7] P5  9 ──┤       ├── 14  P0   [D2]
//               [D6] P4 10 ──┤       ├── 13  P1   [D3]
//               [D5] P3 11 ──┘▁▁▁▁▁▁└── 12  P2   [D4]

#include <Arduino.h>

// ── Clock (Timer1 CTC toggle on OC1A = D9) ───────────────────────────────────

static constexpr uint8_t kClockPin = 9;

static void timer1_init() {
  pinMode(kClockPin, OUTPUT);
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1 = 0;
  TCCR1B |= (1 << WGM12);  // CTC, TOP = OCR1A
  TCCR1A |= (1 << COM1A0); // toggle OC1A on match
  TCCR1B |= (1 << CS10);   // prescaler = 1
}

// freq_kHz: desired frequency. Returns nearest achievable frequency (kHz).
static uint32_t setClock(uint32_t freq_kHz) {
  if (freq_kHz == 0) {
    TCCR1B = 0;
    digitalWrite(kClockPin, LOW);
    return 0;
  }
  uint32_t top = F_CPU / (2000UL * freq_kHz);
  if (top > 0)
    top -= 1;
  if (top > 65535)
    top = 65535;
  OCR1A = (uint16_t)top;
  return F_CPU / (2000UL * (top + 1));
}

// ── SC-01 pin definitions
// ─────────────────────────────────────────────────────

#define PIN_P0 2
#define PIN_P1 3
#define PIN_P2 4
#define PIN_P3 5
#define PIN_P4 6
#define PIN_P5 7
#define PIN_STB 8
#define PIN_AR 10
#define PIN_I1 14
#define PIN_I2 16

// ── Phoneme table
// ─────────────────────────────────────────────────────────────

#define _EH3 0x00  // 59 ms  JACKET
#define _EH2 0x01  // 71 ms  ENLIST
#define _EH1 0x02  // 121ms  HEAVY
#define _PA0 0x03  // 47 ms  (silence)
#define _DT 0x04   // 47 ms  BUTTER
#define _A2 0x05   // 71 ms  MADE
#define _A1 0x06   // 103ms  MADE
#define _ZH 0x07   // 90 ms  AZURE
#define _AH2 0x08  // 71 ms  HONEST
#define _I3 0x09   // 55 ms  INHIBIT
#define _I2 0x0A   // 80 ms  INHIBIT
#define _I1 0x0B   // 121ms  INHIBIT
#define _M 0x0C    // 103ms  MAT
#define _N 0x0D    // 80 ms  SUN
#define _B 0x0E    // 71 ms  BAG
#define _V 0x0F    // 71 ms  VAN
#define _CH 0x10   // 71 ms  CHIP
#define _SH 0x11   // 121ms  SHOP
#define _Z 0x12    // 71 ms  ZOO
#define _AW1 0x13  // 146ms  LAWFUL
#define _NG 0x14   // 121ms  THING
#define _AH1 0x15  // 146ms  FATHER
#define _OO1 0x16  // 103ms  LOOKING
#define _OO 0x17   // 185ms  BOOK
#define _L 0x18    // 103ms  LAND
#define _K 0x19    // 80 ms  TRICK
#define _J 0x1A    // 47 ms  JUDGE
#define _H 0x1B    // 71 ms  HELLO
#define _G 0x1C    // 71 ms  GET
#define _F 0x1D    // 103ms  FAST
#define _D 0x1E    // 55 ms  PAID
#define _S 0x1F    // 90 ms  PASS
#define _A 0x20    // 185ms  DAY
#define _AY 0x21   // 65 ms  DAY
#define _Y1 0x22   // 80 ms  YARD
#define _UH3 0x23  // 47 ms  MISSION
#define _AH 0x24   // 250ms  MOP
#define _P 0x25    // 103ms  PAST
#define _O 0x26    // 185ms  COLD
#define _I 0x27    // 185ms  PIN
#define _U 0x28    // 185ms  MOVE
#define _Y 0x29    // 103ms  ANY
#define _T 0x2A    // 71 ms  TAP
#define _R 0x2B    // 90 ms  RED
#define _E 0x2C    // 185ms  MEET
#define _W 0x2D    // 80 ms  WIN
#define _AE 0x2E   // 185ms  DAD
#define _AE1 0x2F  // 103ms  AFTER
#define _AW2 0x30  // 90 ms  SALTY
#define _UH2 0x31  // 71 ms  ABOUT
#define _UH1 0x32  // 103ms  UNCLE
#define _UH 0x33   // 185ms  CUP
#define _O2 0x34   // 80 ms  FOR
#define _O1 0x35   // 121ms  ABOARD
#define _IU 0x36   // 59 ms  YOU
#define _U1 0x37   // 90 ms  YOU
#define _THV 0x38  // 80 ms  THE
#define _TH 0x39   // 71 ms  THIN
#define _ER 0x3A   // 146ms  BIRD
#define _EH 0x3B   // 185ms  GET
#define _E1 0x3C   // 121ms  BE
#define _AW 0x3D   // 250ms  CALL
#define _PA1 0x3E  // 185ms  (silence)
#define _STOP 0x3F // 47 ms  (stop / end marker)

// Meta-commands (values above 0x3F, never sent to chip)
#define _END 99
#define _INFL0 100 // inflection 0 — I1=0 I2=0
#define _INFL1 101 // inflection 1 — I1=1 I2=0
#define _INFL2 102 // inflection 2 — I1=0 I2=1
#define _INFL3 103 // inflection 3 — I1=1 I2=1
#define _HOLD1 200 // pause 300 ms
#define _HOLD2 201 // pause 600 ms

// ── SC-01 low-level driver
// ────────────────────────────────────────────────────

static void sc01_write_phoneme(byte ph) {
  digitalWrite(PIN_P0, (ph >> 0) & 1);
  digitalWrite(PIN_P1, (ph >> 1) & 1);
  digitalWrite(PIN_P2, (ph >> 2) & 1);
  digitalWrite(PIN_P3, (ph >> 3) & 1);
  digitalWrite(PIN_P4, (ph >> 4) & 1);
  digitalWrite(PIN_P5, (ph >> 5) & 1);

  digitalWrite(PIN_STB, HIGH);
  delayMicroseconds(2);
  digitalWrite(PIN_STB, LOW);
}

static void say(byte phoneme) {
  // Wait until SC-01 A/R goes HIGH (chip ready)
  while (digitalRead(PIN_AR) == LOW)
    ;

  switch (phoneme) {
  case _INFL0:
    digitalWrite(PIN_I1, LOW);
    digitalWrite(PIN_I2, LOW);
    break;
  case _INFL1:
    digitalWrite(PIN_I1, HIGH);
    digitalWrite(PIN_I2, LOW);
    break;
  case _INFL2:
    digitalWrite(PIN_I1, LOW);
    digitalWrite(PIN_I2, HIGH);
    break;
  case _INFL3:
    digitalWrite(PIN_I1, HIGH);
    digitalWrite(PIN_I2, HIGH);
    break;
  case _HOLD1:
    delay(300);
    break;
  case _HOLD2:
    delay(600);
    break;
  default:
    sc01_write_phoneme(phoneme);
    break;
  }
}

static void speak(const byte *message) {
  for (uint8_t i = 0; message[i] != _STOP; i++) {
    say(message[i]);
  }
}

// ── Phrases
// ───────────────────────────────────────────────────────────────────

static const byte votrax[] = {
    _INFL0, _V,     _O,   _T,   _R,     _UH,  _K,   _S, _PA1, // Votrax
    _INFL1, _EH1,   _EH2, _S,   _PA0,                         // S
    _S,     _E1,    _Y,   _PA0,                               // C
    _Z,     _AY,    _I1,  _R,   _O1,    _U1,  _PA0,           // Zero
    _W,     _UH1,   _UH2, _N,   _PA0,                         // One
    _A,     _AY,    _Y,   _PA1, _INFL2,                       // A
    _S,     _P,     _E1,  _Y,   _T,     _CH,  _PA0,           // Speech
    _S,     _I,     _N,   _T,   _EH2,   _S,   _E,   _Z, _ER,
    _PA0,   _INFL3,                           // Synthesizer
    _R,     _EH1,   _EH3, _D,   _Y,     _STOP // Ready
};

// ── Arduino entry points
// ──────────────────────────────────────────────────────

void setup() {
  // SC-01 data bus
  pinMode(PIN_P0, OUTPUT);
  pinMode(PIN_P1, OUTPUT);
  pinMode(PIN_P2, OUTPUT);
  pinMode(PIN_P3, OUTPUT);
  pinMode(PIN_P4, OUTPUT);
  pinMode(PIN_P5, OUTPUT);

  // Control lines
  pinMode(PIN_STB, OUTPUT);
  digitalWrite(PIN_STB, LOW);
  pinMode(PIN_AR, INPUT);
  pinMode(PIN_I1, OUTPUT);
  digitalWrite(PIN_I1, LOW);
  pinMode(PIN_I2, OUTPUT);
  digitalWrite(PIN_I2, LOW);

  // ~727 kHz clock for SC-01 MCX input (Timer1, non-blocking)
  timer1_init();
  setClock(728);

  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  speak(votrax);
  delay(2000);
}
