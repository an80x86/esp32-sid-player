// 6502 işlemci taklidi (Commodore 64'ün işlemcisi MOS 6510 ile aynı komut seti)
//
// İşlemcinin işi basit: bellekten bir komut oku, yap, sonrakine geç.
// Her komut A, X, Y yazmaçları, yığın (S) ve bayraklar (P) üzerinde çalışır.
// Belleğe okuma/yazma busRead / busWrite ile yapılır (böylece SID yazmaçlarını yakalayabiliriz).
#pragma once
#include <stdint.h>

uint8_t busRead(uint16_t a);
void busWrite(uint16_t a, uint8_t v);

class Cpu6502 {
public:
  uint8_t A = 0, X = 0, Y = 0, S = 0xFF, P = 0x24;
  uint16_t PC = 0;
  uint32_t cycles = 0;
  bool jam = false;   // işlemci kilitlendi (geçersiz komut)

  enum { FC = 1, FZ = 2, FI = 4, FD = 8, FB = 16, FU = 32, FV = 64, FN = 128 };

  void step();

private:
  inline void setZN(uint8_t v) { P = (P & ~(FZ | FN)) | (v ? 0 : FZ) | (v & 0x80); }
  inline void push(uint8_t v) { busWrite(0x100 | S--, v); }
  inline uint8_t pull() { return busRead(0x100 | ++S); }
  inline uint8_t fetch() { return busRead(PC++); }
  inline uint16_t fetch16() { uint16_t l = fetch(); return l | (fetch() << 8); }
  inline uint16_t rd16zp(uint8_t a) { return busRead(a) | (busRead((uint8_t)(a + 1)) << 8); }

  // Adresleme türleri
  inline uint16_t aZP()  { return fetch(); }
  inline uint16_t aZPX() { return (uint8_t)(fetch() + X); }
  inline uint16_t aZPY() { return (uint8_t)(fetch() + Y); }
  inline uint16_t aABS() { return fetch16(); }
  inline uint16_t aABX() { return fetch16() + X; }
  inline uint16_t aABY() { return fetch16() + Y; }
  inline uint16_t aINX() { return rd16zp((uint8_t)(fetch() + X)); }
  inline uint16_t aINY() { return rd16zp(fetch()) + Y; }

  void adc(uint8_t v) {
    uint8_t c = P & FC;
    if (P & FD) {   // ondalık (BCD) mod
      int lo = (A & 0x0F) + (v & 0x0F) + c;
      int hi = (A & 0xF0) + (v & 0xF0);
      uint8_t bin = A + v + c;
      if (lo > 9) lo += 6;
      if (lo > 0x0F) hi += 0x10;
      P &= ~(FZ | FN | FV | FC);
      if (!bin) P |= FZ;
      if (hi & 0x80) P |= FN;
      if (~(A ^ v) & (A ^ hi) & 0x80) P |= FV;
      if (hi > 0x90) hi += 0x60;
      if (hi > 0xFF) P |= FC;
      A = (hi & 0xF0) | (lo & 0x0F);
    } else {
      uint16_t r = A + v + c;
      P &= ~(FC | FV);
      if (r > 0xFF) P |= FC;
      if (~(A ^ v) & (A ^ r) & 0x80) P |= FV;
      A = (uint8_t)r;
      setZN(A);
    }
  }
  void sbc(uint8_t v) {
    if (P & FD) {
      int c = (P & FC) ? 0 : 1;
      uint16_t bin = A - v - c;
      int lo = (A & 0x0F) - (v & 0x0F) - c;
      int hi = (A & 0xF0) - (v & 0xF0);
      if (lo & 0x10) { lo -= 6; hi -= 0x10; }
      if (hi & 0x100) hi -= 0x60;
      P &= ~(FC | FZ | FN | FV);
      if (bin < 0x100) P |= FC;
      if (!(uint8_t)bin) P |= FZ;
      if (bin & 0x80) P |= FN;
      if ((A ^ v) & (A ^ bin) & 0x80) P |= FV;
      A = (hi & 0xF0) | (lo & 0x0F);
    } else {
      adc(~v);
    }
  }
  inline void cmp(uint8_t r, uint8_t v) { P = (P & ~FC) | (r >= v ? FC : 0); setZN((uint8_t)(r - v)); }
  inline uint8_t asl(uint8_t v) { P = (P & ~FC) | (v >> 7); v <<= 1; setZN(v); return v; }
  inline uint8_t lsr(uint8_t v) { P = (P & ~FC) | (v & 1); v >>= 1; setZN(v); return v; }
  inline uint8_t rol(uint8_t v) { uint8_t c = P & FC; P = (P & ~FC) | (v >> 7); v = (v << 1) | c; setZN(v); return v; }
  inline uint8_t ror(uint8_t v) { uint8_t c = P & FC; P = (P & ~FC) | (v & 1); v = (v >> 1) | (c << 7); setZN(v); return v; }
  inline uint8_t inc8(uint8_t v) { v++; setZN(v); return v; }
  inline uint8_t dec8(uint8_t v) { v--; setZN(v); return v; }
  inline void bitTest(uint8_t v) { P = (P & ~(FZ | FV | FN)) | ((A & v) ? 0 : FZ) | (v & 0xC0); }
  inline void branch(bool kosul) {
    int8_t o = (int8_t)fetch();
    if (kosul) { PC += o; cycles++; }
  }
};

// --- Komut grupları için kısaltmalar ---
// Grup 1: ORA AND EOR ADC LDA CMP SBC (8 adresleme türü)
#define G1(base, EXPR) \
  case base + 0x09: { uint8_t v = fetch(); EXPR; } break; \
  case base + 0x05: { uint8_t v = busRead(aZP()); EXPR; } break; \
  case base + 0x15: { uint8_t v = busRead(aZPX()); EXPR; } break; \
  case base + 0x0D: { uint8_t v = busRead(aABS()); EXPR; } break; \
  case base + 0x1D: { uint8_t v = busRead(aABX()); EXPR; } break; \
  case base + 0x19: { uint8_t v = busRead(aABY()); EXPR; } break; \
  case base + 0x01: { uint8_t v = busRead(aINX()); EXPR; } break; \
  case base + 0x11: { uint8_t v = busRead(aINY()); EXPR; } break;

// Grup 2: ASL ROL LSR ROR DEC INC (oku - değiştir - yaz)
#define G2(base, F) \
  case base + 0x06: { uint16_t a = aZP();  busWrite(a, F(busRead(a))); } break; \
  case base + 0x16: { uint16_t a = aZPX(); busWrite(a, F(busRead(a))); } break; \
  case base + 0x0E: { uint16_t a = aABS(); busWrite(a, F(busRead(a))); } break; \
  case base + 0x1E: { uint16_t a = aABX(); busWrite(a, F(busRead(a))); } break;

// Grup 3: belgelenmemiş komutlar SLO RLA SRE RRA DCP ISC
#define G3(base, EXPR) \
  case base + 0x07: { uint16_t a = aZP();  uint8_t v = busRead(a); EXPR; } break; \
  case base + 0x17: { uint16_t a = aZPX(); uint8_t v = busRead(a); EXPR; } break; \
  case base + 0x0F: { uint16_t a = aABS(); uint8_t v = busRead(a); EXPR; } break; \
  case base + 0x1F: { uint16_t a = aABX(); uint8_t v = busRead(a); EXPR; } break; \
  case base + 0x1B: { uint16_t a = aABY(); uint8_t v = busRead(a); EXPR; } break; \
  case base + 0x03: { uint16_t a = aINX(); uint8_t v = busRead(a); EXPR; } break; \
  case base + 0x13: { uint16_t a = aINY(); uint8_t v = busRead(a); EXPR; } break;

inline void Cpu6502::step() {
  uint8_t op = fetch();
  cycles += 3;   // ortalama komut süresi (yaklaşık)
  switch (op) {
    G1(0x00, A |= v; setZN(A))
    G1(0x20, A &= v; setZN(A))
    G1(0x40, A ^= v; setZN(A))
    G1(0x60, adc(v))
    G1(0xA0, A = v; setZN(A))
    G1(0xC0, cmp(A, v))
    G1(0xE0, sbc(v))
    case 0xEB: sbc(fetch()); break;

    // STA (0x89 = STA #imm yok, belgelenmemiş NOP)
    case 0x85: busWrite(aZP(), A); break;
    case 0x95: busWrite(aZPX(), A); break;
    case 0x8D: busWrite(aABS(), A); break;
    case 0x9D: busWrite(aABX(), A); break;
    case 0x99: busWrite(aABY(), A); break;
    case 0x81: busWrite(aINX(), A); break;
    case 0x91: busWrite(aINY(), A); break;
    // STX / STY
    case 0x86: busWrite(aZP(), X); break;
    case 0x96: busWrite(aZPY(), X); break;
    case 0x8E: busWrite(aABS(), X); break;
    case 0x84: busWrite(aZP(), Y); break;
    case 0x94: busWrite(aZPX(), Y); break;
    case 0x8C: busWrite(aABS(), Y); break;
    // LDX
    case 0xA2: X = fetch(); setZN(X); break;
    case 0xA6: X = busRead(aZP()); setZN(X); break;
    case 0xB6: X = busRead(aZPY()); setZN(X); break;
    case 0xAE: X = busRead(aABS()); setZN(X); break;
    case 0xBE: X = busRead(aABY()); setZN(X); break;
    // LDY
    case 0xA0: Y = fetch(); setZN(Y); break;
    case 0xA4: Y = busRead(aZP()); setZN(Y); break;
    case 0xB4: Y = busRead(aZPX()); setZN(Y); break;
    case 0xAC: Y = busRead(aABS()); setZN(Y); break;
    case 0xBC: Y = busRead(aABX()); setZN(Y); break;
    // CPX / CPY / BIT
    case 0xE0: cmp(X, fetch()); break;
    case 0xE4: cmp(X, busRead(aZP())); break;
    case 0xEC: cmp(X, busRead(aABS())); break;
    case 0xC0: cmp(Y, fetch()); break;
    case 0xC4: cmp(Y, busRead(aZP())); break;
    case 0xCC: cmp(Y, busRead(aABS())); break;
    case 0x24: bitTest(busRead(aZP())); break;
    case 0x2C: bitTest(busRead(aABS())); break;

    // Kaydırma / artırma / azaltma
    case 0x0A: A = asl(A); break;
    case 0x2A: A = rol(A); break;
    case 0x4A: A = lsr(A); break;
    case 0x6A: A = ror(A); break;
    G2(0x00, asl)
    G2(0x20, rol)
    G2(0x40, lsr)
    G2(0x60, ror)
    G2(0xC0, dec8)
    G2(0xE0, inc8)
    case 0xE8: X++; setZN(X); break;
    case 0xC8: Y++; setZN(Y); break;
    case 0xCA: X--; setZN(X); break;
    case 0x88: Y--; setZN(Y); break;

    // Aktarmalar
    case 0xAA: X = A; setZN(X); break;
    case 0xA8: Y = A; setZN(Y); break;
    case 0x8A: A = X; setZN(A); break;
    case 0x98: A = Y; setZN(A); break;
    case 0xBA: X = S; setZN(X); break;
    case 0x9A: S = X; break;

    // Yığın
    case 0x48: push(A); break;
    case 0x68: A = pull(); setZN(A); break;
    case 0x08: push(P | FB | FU); break;
    case 0x28: P = (pull() & ~FB) | FU; break;

    // Atlama / alt program
    case 0x4C: PC = fetch16(); break;
    case 0x6C: {   // JMP (ind) - sayfa sınırı hatası dahil
      uint16_t a = fetch16();
      uint16_t b = (a & 0xFF00) | (uint8_t)(a + 1);
      PC = busRead(a) | (busRead(b) << 8);
    } break;
    case 0x20: { uint16_t a = fetch16(); uint16_t r = PC - 1; push(r >> 8); push(r & 0xFF); PC = a; } break;
    case 0x60: { uint16_t l = pull(); uint16_t h = pull(); PC = ((h << 8) | l) + 1; } break;
    case 0x40: { P = (pull() & ~FB) | FU; uint16_t l = pull(); uint16_t h = pull(); PC = (h << 8) | l; } break;
    case 0x00: {   // BRK
      PC++;
      push(PC >> 8); push(PC & 0xFF); push(P | FB | FU);
      P |= FI;
      PC = busRead(0xFFFE) | (busRead(0xFFFF) << 8);
    } break;

    // Dallanmalar
    case 0x10: branch(!(P & FN)); break;
    case 0x30: branch(P & FN); break;
    case 0x50: branch(!(P & FV)); break;
    case 0x70: branch(P & FV); break;
    case 0x90: branch(!(P & FC)); break;
    case 0xB0: branch(P & FC); break;
    case 0xD0: branch(!(P & FZ)); break;
    case 0xF0: branch(P & FZ); break;

    // Bayraklar
    case 0x18: P &= ~FC; break;
    case 0x38: P |= FC; break;
    case 0x58: P &= ~FI; break;
    case 0x78: P |= FI; break;
    case 0xB8: P &= ~FV; break;
    case 0xD8: P &= ~FD; break;
    case 0xF8: P |= FD; break;

    // NOP'lar (belgelenmemiş olanlar dahil)
    case 0xEA: case 0x1A: case 0x3A: case 0x5A: case 0x7A: case 0xDA: case 0xFA: break;
    case 0x80: case 0x82: case 0x89: case 0xC2: case 0xE2:
    case 0x04: case 0x44: case 0x64: case 0x14: case 0x34: case 0x54: case 0x74: case 0xD4: case 0xF4:
      PC++; break;
    case 0x0C: case 0x1C: case 0x3C: case 0x5C: case 0x7C: case 0xDC: case 0xFC:
      PC += 2; break;

    // Belgelenmemiş: LAX / SAX
    case 0xA7: A = X = busRead(aZP()); setZN(A); break;
    case 0xB7: A = X = busRead(aZPY()); setZN(A); break;
    case 0xAF: A = X = busRead(aABS()); setZN(A); break;
    case 0xBF: A = X = busRead(aABY()); setZN(A); break;
    case 0xA3: A = X = busRead(aINX()); setZN(A); break;
    case 0xB3: A = X = busRead(aINY()); setZN(A); break;
    case 0xAB: A = X = fetch(); setZN(A); break;
    case 0x87: busWrite(aZP(), A & X); break;
    case 0x97: busWrite(aZPY(), A & X); break;
    case 0x8F: busWrite(aABS(), A & X); break;
    case 0x83: busWrite(aINX(), A & X); break;

    // Belgelenmemiş: oku-değiştir-yaz + işlem
    G3(0x00, v = asl(v); busWrite(a, v); A |= v; setZN(A))
    G3(0x20, v = rol(v); busWrite(a, v); A &= v; setZN(A))
    G3(0x40, v = lsr(v); busWrite(a, v); A ^= v; setZN(A))
    G3(0x60, v = ror(v); busWrite(a, v); adc(v))
    G3(0xC0, v--; busWrite(a, v); cmp(A, v))
    G3(0xE0, v++; busWrite(a, v); sbc(v))

    // Belgelenmemiş: diğerleri
    case 0x0B: case 0x2B: A &= fetch(); setZN(A); P = (P & ~FC) | (A >> 7); break;   // ANC
    case 0x4B: A &= fetch(); A = lsr(A); break;                                       // ALR
    case 0x6B: A &= fetch(); A = ror(A);                                              // ARR
               P = (P & ~(FC | FV)) | ((A >> 6) & 1) | (((A >> 6) ^ (A >> 5)) & 1 ? FV : 0); break;
    case 0xCB: { uint8_t v = fetch(); uint8_t t = A & X; P = (P & ~FC) | (t >= v ? FC : 0); X = t - v; setZN(X); } break; // SBX

    default:   // JAM: işlemci kilitlenir
      jam = true;
      PC--;
      break;
  }
}
