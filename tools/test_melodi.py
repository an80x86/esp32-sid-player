"""Kendi test SID müziğimizi üretir: 6502 assembly yazar, ACME ile derler, PSID dosyası yapar."""
import struct, subprocess, sys, os

CLOCK = 985248  # PAL C64
def sidfreq(hz): return round(hz * 16777216 / CLOCK)
def note(name, octave):
    names = ['C','C#','D','D#','E','F','F#','G','G#','A','A#','B']
    n = names.index(name) + (octave + 1) * 12          # MIDI numarası
    return sidfreq(440 * 2 ** ((n - 69) / 12))

# Akorlar: Lam - Fa - Do - Sol  (bas notası, arpej notaları)
akorlar = [
    (note('A',2), [note('A',4), note('C',5), note('E',5)]),
    (note('F',2), [note('F',4), note('A',4), note('C',5)]),
    (note('C',3), [note('C',5), note('E',5), note('G',5)]),
    (note('G',2), [note('G',4), note('B',4), note('D',5)]),
]
def tablo(ad, degerler):
    return f"{ad}:  !byte " + ",".join(f"${v:02x}" for v in degerler)

asm = f"""
tick  = $f0
step  = $f1
chord = $f2
arpi  = $f3
hatoff= $f4
pwl   = $f5
pwh   = $f6

* = $1000
        jmp init
        jmp play

init:   lda #0
        ldx #$18
clr:    sta $d400,x
        dex
        bpl clr
        lda #$0f
        sta $d418          ; ses seviyesi 15
        lda #$09
        sta $d405          ; bas: attack 0, decay 9
        lda #$a8
        sta $d406          ; bas: sustain 10, release 8
        lda #$00
        sta $d40c          ; arpej: attack 0, decay 0
        lda #$a6
        sta $d40d          ; arpej: sustain 10, release 6
        lda #$41
        sta $d40b          ; arpej: kare dalga + gate
        lda #$00
        sta $d413
        sta $d414          ; hi-hat: çok kısa
        lda #$f0
        sta $d40f          ; hi-hat: yüksek frekanslı gürültü
        lda #0
        sta tick
        sta step
        sta chord
        sta arpi
        sta hatoff
        sta pwl
        lda #$08
        sta pwh
        ldy #0
        lda basslo,y
        sta $d400
        lda basshi,y
        sta $d401
        lda #$21
        sta $d404          ; bas: testere + gate
        rts

play:   lda hatoff
        beq nohat
        lda #$80
        sta $d412          ; hi-hat gate kapat
        lda #0
        sta hatoff
nohat:
        ldx arpi           ; --- arpej: her karede sonraki nota
        inx
        cpx #3
        bne arpok
        ldx #0
arpok:  stx arpi
        lda chord
        asl
        clc
        adc chord
        clc
        adc arpi
        tay
        lda arplo,y
        sta $d407
        lda arphi,y
        sta $d408
        lda pwl            ; --- darbe genişliği yavaşça değişsin (PWM)
        clc
        adc #48
        sta pwl
        sta $d409
        lda pwh
        adc #0
        and #$0f
        sta pwh
        sta $d40a
        inc tick           ; --- zamanlama: her 6 karede bir adım
        lda tick
        cmp #5
        bne t6
        lda step
        clc
        adc #1
        and #3
        bne out
        lda #$20
        sta $d404          ; bas yeniden vurmadan önce gate kapat
        rts
t6:     cmp #6
        bne out
        lda #0
        sta tick
        lda #$81
        sta $d412          ; hi-hat vur
        lda #1
        sta hatoff
        inc step
        lda step
        and #31
        sta step
        tax
        lsr
        lsr
        lsr
        sta chord
        txa
        and #3
        bne out
        ldy chord
        lda basslo,y
        sta $d400
        lda basshi,y
        sta $d401
        lda #$21
        sta $d404          ; bas vur
out:    rts

{tablo('basslo', [a[0] & 0xff for a in akorlar])}
{tablo('basshi', [a[0] >> 8 for a in akorlar])}
{tablo('arplo', [n & 0xff for a in akorlar for n in a[1]])}
{tablo('arphi', [n >> 8 for a in akorlar for n in a[1]])}
"""

cikis = sys.argv[1]
tmp = cikis + ".asm"
open(tmp, "w").write(asm)
subprocess.run(["acme", "-f", "plain", "-o", cikis + ".bin", tmp], check=True)
kod = open(cikis + ".bin", "rb").read()
os.remove(cikis + ".bin")

def s32(s): return s.encode("latin-1")[:32].ljust(32, b"\0")
baslik = b"PSID" + struct.pack(">HHHHHHHI", 2, 0x7C, 0x1000, 0x1000, 0x1003, 1, 1, 0)
baslik += s32("ESP32 Test Melodisi") + s32("ESP32 Muzik Kutusu") + s32("2026")
baslik += struct.pack(">HBBBB", 0x0014, 0, 0, 0, 0)   # bayraklar: PAL, 6581
assert len(baslik) == 0x7C
open(cikis, "wb").write(baslik + kod)
print(f"{cikis}: {len(kod)} bayt kod")
