# Changelog — ARA 323

Todas as mudanças relevantes do projeto, em ordem cronológica inversa.

## 1.0.0 — 2026-12-08

Primeira versão estável: agente de transformadas de Fourier em
C++17, com CLI, servidor web local e gráficos SVG.

### FFT / DFT

- FFT radix-2 iterativa (Cooley-Tukey) implementada à mão, só com
  a biblioteca padrão; DFT ingênua para conferir e para N que
  não é potência de 2; IFFT com round-trip exato.
- Frequência dominante e amplitude por projeção DFT direta.

### Série de Fourier

- Coeficientes a_n e b_n por fórmula fechada (quadrada, serra e
  triângulo) e por integração numérica (Simpson) — os dois
  caminhos conferidos nos testes.
- Somas parciais com o overshoot de Gibbs documentado.

### Laplace

- Tabela de fórmulas fechadas (exp, seno, cosseno, degrau, t^n)
  e integração numérica por Simpson, que concorda com a tabela
  dentro de 1e-4 — inclusive sin(a t) em s = 0, com o limite
  superior escolhido para anular o termo de borda.

### Convolução

- Linear, circular e verificação do teorema da convolução
  (FFT do produto das FFTs).

### Filtros

- Passa-baixas e passa-altas ideais por máscara no espectro,
  resposta de Butterworth (ordem 2) e média móvel no tempo.

### CLI

- `--version`, `demo` (padrão), `espectro`, `serie`, `laplace`,
  `convolucao`, `filtro` e `serve [--port 3230]`, sem
  dependências externas.

### Web

- Servidor HTTP em `127.0.0.1:3230` com sockets POSIX.
- Página com seletor de sinal, espectro em SVG e série de
  Fourier.
- API JSON: `/api/sinais`, `/api/espectro`, `/api/espectro.svg`,
  `/api/onda.svg`, `/api/serie.svg`, `/api/laplace`,
  `/api/convolucao`.

### Testes / CI

- Mais de 45 testes: FFT com valores conhecidos, FFT vs DFT,
  Parseval, IFFT, coeficientes e somas parciais, Gibbs,
  convolução exata e teorema, Laplace tabela + numérica,
  filtros, frequência dominante, JSON, SVG e a API web rota
  a rota.
- CI com g++-13: `make`, `make test` e smoke test do `demo`.
