<div align="center">
  <img src="assets/logo.svg" width="560" alt="ARA 323 — Fourier Agent">
  <p><strong>🌊 O mundo é uma soma de senos.</strong></p>
  <p>Transformadas de Fourier em C++17 puro: FFT, série de Fourier, Laplace, convolução e filtros — com a onda e o espectro desenhados em SVG no navegador.</p>
  <p>
    <img src="https://img.shields.io/badge/vers%C3%A3o-1.0.0-7c4dff?style=flat-square" alt="versão 1.0.0">
    <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white" alt="C++17">
    <img src="https://img.shields.io/badge/licen%C3%A7a-MIT-00c853?style=flat-square" alt="licença MIT">
    <img src="https://github.com/allyxzs/ara323/actions/workflows/ci.yml/badge.svg" alt="CI">
  </p>
</div>

---

## ✨ O que é o ARA 323?

Qualquer sinal — uma nota musical, uma onda quadrada, o ruído de um microfone — é uma soma de senos e cossenos. A transformada de Fourier é a lente que revela **quais frequências estão escondidas dentro da onda**. O ARA 323 é um agente que vive nesse mundo: ele decompõe o sinal, desenha o espectro, reconstrói a onda harmônico por harmônico e mostra por que um filtro deixa passar o grave e corta o agudo.

> 🧭 **Pense nele como um tradutor entre dois mundos:** no tempo, você vê a onda subindo e descendo; na frequência, você vê as notas que a compõem — e o ARA 323 fala as duas línguas.

![Prévia ilustrativa da onda quadrada com a soma parcial N=9](assets/wave.svg)

Tudo em **C++17, só a biblioteca padrão** — a FFT é implementada à mão, sem FFTW nem dependências externas. Os testes conferem cada número contra a DFT ingênua e contra as fórmulas fechadas.

## 🧮 Transformadas

| Transformada | O que faz | Onde vive |
| --- | --- | --- |
| **DFT / FFT** | Decompõe N amostras em N frequências (Cooley-Tukey radix-2) | `src/fft.h` |
| **Série de Fourier** | Reconstrói ondas periódicas somando senos e cossenos | `src/series.h` |
| **Laplace** | Leva o problema do tempo para o domínio `s` (tabela + Simpson) | `src/laplace.h` |
| **Convolução** | Mistura dois sinais, no tempo e via teorema (FFT do produto) | `src/convolution.h` |
| **Filtros** | Passa-baixas / passa-altas por máscara no espectro | `src/filters.h` |

Valores que o projeto garante: **a FFT do seno tem só dois bins** (|X[1]| = |X[7]| = 4, o resto é zero), **a FFT concorda com a DFT até 1e-9**, **a série da quadrada com N=5 termos vale 1,0631 em t = π/2** (o valor exato é 1), **o overshoot de Gibbs é 8,94% do salto** e **o passa-baixas com corte em 5 Hz preserva o tom de 1 Hz e zera o de 20 Hz**.

## 🔢 A série de Fourier formando a quadrada

Cada harmônico ímpar aproxima um pouco mais a onda quadrada — mas perto do salto ela sempre ultrapassa: é o fenômeno de Gibbs, descoberto em 1899:

![Animação: a série de Fourier formando a onda quadrada](assets/demo.gif)

## 🏗️ Como funciona

```mermaid
flowchart LR
    A[CLI ou Web] --> B[Sinais]
    B --> C[FFT / DFT]
    C --> D[Espectro]
    C --> E[Filtros]
    D --> F[JSON]
    D --> G[SVG]
    E --> H[Tempo]
    G --> I[Navegador]
```

1. **Gera:** os sinais são amostras determinísticas — seno, quadrada, serra, triângulo, chirp e ruído com semente fixa.
2. **Transforma:** a FFT radix-2 decompõe o sinal; a DFT ingênua confere o resultado nos testes.
3. **Filtra:** a máscara no espectro zera as frequências fora da faixa e a inversa volta ao tempo.
4. **Mostra:** a CLI imprime o relatório em texto e o servidor web desenha a onda e o espectro em SVG.

## 🖼️ O espectro de dois tons

Um sinal com 1 Hz e 20 Hz tem exatamente dois picos no espectro — e é por isso que um filtro consegue separar os dois:

![Espectro de um sinal com 1 Hz e 20 Hz](assets/print.png)

## 📦 Instalação

Requer g++ **13+** e `make` (só a biblioteca padrão, nenhuma dependência externa).

```bash
sudo apt install g++ make
git clone https://github.com/allyxzs/ara323.git
cd ara323
make
```

## 🚀 Uso

```bash
./ara323 --version   # ARA 323 1.0.0
./ara323             # relatório demo (padrão)
./ara323 demo        # o mesmo, explícito
./ara323 espectro --sinal seno --freq 5 --n 100 --taxa 100
./ara323 serie --onda quadrada --harmonicos 5 --t 1.5707963
./ara323 laplace --funcao exp --param 2 --s 1
./ara323 convolucao --a 1,2,3 --b 0,1,0.5
./ara323 filtro --corte 5 --tipo baixo
./ara323 serve       # web em http://127.0.0.1:3230
./ara323 serve --port 8080
```

### Relatório demo

```bash
$ ./ara323 demo
ARA 323 — Transformadas de Fourier (demo)
FFT radix-2, série de Fourier, Laplace, convolução, filtros

Seno sin(2 pi n / 8), N = 8 — magnitudes |X[k]|:
  X[0]=1.14424e-17  X[1]=4  X[2]=1.65298e-16  X[3]=5.32227e-16  X[4]=2.33487e-16  X[5]=2.22045e-16  X[6]=1.65298e-16  X[7]=4
  bin dominante: 1 Hz (fs = 8 Hz)

FFT vs DFT (sinal fixo N=8): erro máximo 5.17893e-15
Parseval: sum |x|^2 = 20.25, (1/N) sum |X|^2 = 20.25

Onda quadrada em t = pi/2 (valor exato: 1):
  N=1: 1.27324
  N=3: 1.103474
  N=5: 1.063054
  N=11: 1.028878
  Gibbs (N=50, pico perto de t=0): 1.178836 (overshoot de 8.941812% do salto de 2)

Convolução [1,2,3] * [0,1,0.5] = [0, 1, 2.5, 4, 1.5]
  erro do teorema da convolução: 2.22045e-16

Laplace (tabela | numérica):
  L{e^(-2t)} em s=1: 0.333333 | 0.333333
  L{sin(3t)} em s=0: 0.333333 | 0.333333
  L{1} em s=2: 0.5 | 0.5
  L{t} em s=2: 0.25 | 0.25

Filtro (dois tons 1 Hz + 20 Hz, fs=100 Hz, N=200):
  antes:        amp 1 Hz = 1, amp 20 Hz = 1
  passa-baixas (corte 5 Hz): amp 1 Hz = 1, amp 20 Hz = 1.02023e-15
  passa-altas (corte 5 Hz):  amp 1 Hz = 6.90481e-16, amp 20 Hz = 1
  Butterworth ordem 2 (corte 5 Hz): |H(1 Hz)| = 0.999201, |H(20 Hz)| = 0.062378

Web: ara323 serve  (http://127.0.0.1:3230)
```

### Espectro de um sinal

```bash
$ ./ara323 espectro --sinal seno --freq 5 --n 100 --taxa 100
ARA 323 — espectro de seno (freq=5 Hz, N=100, fs=100 Hz)
Frequência dominante: 5 Hz
Top 5 bins (freq Hz : magnitude):
  5 Hz : 50
  42 Hz : 1.26882e-13
  44 Hz : 9.42108e-14
  35 Hz : 8.00816e-14
  49 Hz : 7.83699e-14
```

### Série de Fourier

```bash
$ ./ara323 serie --onda quadrada --harmonicos 5 --t 1.5707963
ARA 323 — série de Fourier da onda quadrada (N=5 harmônicos, t=1.570796)
Coeficientes:
  a_1 = 0, b_1 = 1.27324
  a_2 = 0, b_2 = 0
  a_3 = 0, b_3 = 0.424413
  a_4 = 0, b_4 = 0
  a_5 = 0, b_5 = 0.254648
Soma parcial: 1.063054
Valor exato da onda: 1
```

### Laplace e convolução

```bash
$ ./ara323 laplace --funcao exp --param 2 --s 1
ARA 323 — Laplace de exp (param=2, s=1)
Tabela: 0.333333
Numérica (Simpson): 0.333333

$ ./ara323 convolucao --a 1,2,3 --b 0,1,0.5
ARA 323 — convolução linear
[0, 1, 2.5, 4, 1.5]
Erro do teorema da convolução: 2.22045e-16
```

## 🌐 Servidor web

```bash
./ara323 serve   # http://127.0.0.1:3230
```

A página tem um seletor de sinal, mostra o espectro em SVG e a série de Fourier com o número de harmônicos escolhido:

| Método | Rota | Retorno |
| --- | --- | --- |
| `GET` | `/` | Página com seletor de sinal e gráficos |
| `GET` | `/api/sinais` | Sinais disponíveis em JSON |
| `GET` | `/api/espectro?sinal=seno&freq=5&n=100&taxa=100` | Espectro em JSON (bins e dominante) |
| `GET` | `/api/espectro.svg?sinal=seno&freq=5&n=100&taxa=100` | Espectro em SVG |
| `GET` | `/api/onda.svg?sinal=quadrada&freq=1&n=200&taxa=100` | Onda no tempo em SVG |
| `GET` | `/api/serie.svg?onda=quadrada&harmonicos=9` | Série de Fourier em SVG |
| `GET` | `/api/laplace?funcao=exp&param=2&s=1` | Laplace (tabela e numérica) em JSON |
| `GET` | `/api/convolucao?a=1,2,3&b=0,1,0.5` | Convolução em JSON |

```bash
$ curl -s "http://127.0.0.1:3230/api/espectro?sinal=seno&freq=5&n=100&taxa=100" | head -c 200
{"sinal":"seno","freq":5,"n":100,"taxa":100,"dominante":5,"bins":[{"f":0,"mag":7.04992e-15},{"f":1,"mag":4.05063e-15},{"f":2,"mag":1.78812e-14},{"f":3,"mag":5.89655e-15},{"f":4,"mag":5.40302e-15},{"f":5,"mag":50},{"f":6,
```

## 🗂️ Estrutura do projeto

```text
Makefile               build principal: make, make test, make clean
src/
  complex.h            std::complex<double> (stdlib, sem tipo próprio)
  fft.h/.cpp           DFT, FFT radix-2, IFFT, dominante, amplitude
  signals.h/.cpp       seno, quadrada, serra, triângulo, chirp, ruído
  series.h/.cpp        coeficientes e somas parciais de Fourier
  laplace.h/.cpp       tabela de Laplace + Simpson numérico
  convolution.h/.cpp   linear, circular e teorema da convolução
  filters.h/.cpp       passa-baixas/altas, Butterworth, média móvel
  svg.h/.cpp           onda, espectro e série em SVG
  json.h/.cpp          JSON manual (sem biblioteca externa)
  web.h/.cpp           servidor HTTP com sockets POSIX + API JSON
  main.cpp             CLI: demo, espectro, serie, laplace,
                       convolucao, filtro, serve, --version
tests/
  test_main.cpp        54 testes, runner próprio (sem framework)
assets/                logo.svg, wave.svg, demo.gif, print.png
tools/make_gifs.py     gera demo.gif, print.png e wave.svg com PIL
LICENSE                licença MIT
CHANGELOG.md           histórico de versões
```

## ✅ Testes

```bash
make
make test
./ara323 demo
```

A suíte cobre a FFT com valores conhecidos ([1,0,0,0] → [1,1,1,1]; [0,1,0,0] → [1,−i,−1,i]), FFT vs DFT, Parseval, IFFT, os coeficientes da série (b₁ da quadrada = 4/π), as somas parciais, o overshoot de Gibbs, a convolução exata e o teorema, Laplace por tabela e por Simpson, os filtros com o sinal de dois tons, a frequência dominante, JSON, SVG e a API web rota a rota — incluindo 400, 404 e 405.

## 🗺️ Roadmap

- Janela de Hann/Hamming para reduzir o vazamento espectral
- STFT: o espectrograma de sinais que mudam com o tempo
- Transformada discreta de cosseno (DCT) e compressão
- Filtros FIR desenhados no navegador (janela + corte)

## 📄 Licença

MIT — veja [LICENSE](LICENSE).
