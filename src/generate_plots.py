#!/usr/bin/env python3
"""
generate_plots.py

Le results.csv (gerado por benchmark.c) e produz as Figuras 2, 3 e 4
usadas no artigo:
  - Figura 2: tempo medio de busca x N, por massa de dados
  - Figura 3: numero de nos e memoria estimada x N (massa aleatoria)
  - Figura 4: tempo medio de insercao e remocao x N

Requisitos: pandas, matplotlib
    pip install pandas matplotlib --break-system-packages

Uso:
    python3 generate_plots.py [caminho/para/results.csv]
"""

import sys

try:
    import pandas as pd
    import matplotlib.pyplot as plt
except ModuleNotFoundError as e:
    missing = e.name
    print(f"Erro: dependência Python ausente: {missing}")
    print("Instale as dependências com: pip install -r ../requirements.txt")
    sys.exit(1)

CSV_PATH = sys.argv[1] if len(sys.argv) > 1 else "results.csv"
OUT_DIR = "."

df = pd.read_csv(CSV_PATH)

masses = ["Aleatoria", "Sequencial", "Prefixo semelhante"]
mass_titles = {
    "Aleatoria": "Massa Aleatória",
    "Sequencial": "Massa Sequencial",
    "Prefixo semelhante": "Massa Prefixo semelhante",
}
struct_style = {
    "Binaria": {"color": "tab:blue", "marker": "o", "label": "Binária (m=2)"},
    "m=4": {"color": "tab:red", "marker": "s", "label": "4-ária (m=4)"},
}

# ---------- Figura 2: tempo medio de busca por massa ----------
fig, axes = plt.subplots(1, 3, figsize=(15, 4.2))
for ax, massa in zip(axes, masses):
    sub = df[df["Massa"] == massa]
    for estrutura, style in struct_style.items():
        s = sub[sub["Estrutura"] == estrutura].sort_values("N")
        ax.plot(s["N"], s["Busca_us"], marker=style["marker"],
                color=style["color"], label=style["label"])
    ax.set_xscale("log")
    ax.set_title(mass_titles[massa])
    ax.set_xlabel("Número de IPs (N)")
    ax.set_ylabel("Tempo médio de busca (µs/op)")
    ax.grid(True, alpha=0.3)
    ax.legend()
fig.suptitle("Figura 2. Tempo médio de busca (µs/op) em função da quantidade de IPs, por massa de dados.")
fig.tight_layout()
fig.savefig(f"{OUT_DIR}/figura2_tempo_busca.png", dpi=150)
plt.close(fig)

# ---------- Figura 3: numero de nos e memoria (massa aleatoria) ----------
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11, 4.2))
sub = df[df["Massa"] == "Aleatoria"]
for estrutura, style in struct_style.items():
    s = sub[sub["Estrutura"] == estrutura].sort_values("N")
    ax1.plot(s["N"], s["Nos"], marker=style["marker"], color=style["color"], label=style["label"])
    ax2.plot(s["N"], s["Memoria_KB"] / 1024.0, marker=style["marker"], color=style["color"], label=style["label"])
ax1.set_xscale("log")
ax1.set_title("Número de nós (massa aleatória)")
ax1.set_xlabel("Número de IPs (N)")
ax1.set_ylabel("Nós")
ax1.grid(True, alpha=0.3)
ax1.legend()
ax2.set_xscale("log")
ax2.set_title("Memória estimada (massa aleatória)")
ax2.set_xlabel("Número de IPs (N)")
ax2.set_ylabel("Memória (MB)")
ax2.grid(True, alpha=0.3)
ax2.legend()
fig.suptitle("Figura 3. Número de nós e memória estimada em função da quantidade de IPs (massa aleatória).")
fig.tight_layout()
fig.savefig(f"{OUT_DIR}/figura3_nos_memoria.png", dpi=150)
plt.close(fig)

# ---------- Figura 4: tempo de insercao e remocao ----------
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11, 4.2))
line_style = {"Aleatoria": "-", "Sequencial": ":", "Prefixo semelhante": "--"}
for massa in masses:
    sub = df[df["Massa"] == massa]
    for estrutura, style in struct_style.items():
        s = sub[sub["Estrutura"] == estrutura].sort_values("N")
        label = f"{style['label']} {massa}"
        ax1.plot(s["N"], s["Insercao_us"], line_style[massa], marker=style["marker"],
                  color=style["color"], label=label, markersize=4)
        ax2.plot(s["N"], s["Remocao_us"], line_style[massa], marker=style["marker"],
                  color=style["color"], label=label, markersize=4)
ax1.set_xscale("log")
ax1.set_title("Tempo de inserção")
ax1.set_xlabel("Número de IPs (N)")
ax1.set_ylabel("µs/op")
ax1.grid(True, alpha=0.3)
ax1.legend(fontsize=7)
ax2.set_xscale("log")
ax2.set_title("Tempo de remoção")
ax2.set_xlabel("Número de IPs (N)")
ax2.set_ylabel("µs/op")
ax2.grid(True, alpha=0.3)
ax2.legend(fontsize=7)
fig.suptitle("Figura 4. Tempo médio de inserção e de remoção em função da quantidade de IPs.")
fig.tight_layout()
fig.savefig(f"{OUT_DIR}/figura4_insercao_remocao.png", dpi=150)
plt.close(fig)

print("Figuras geradas: figura2_tempo_busca.png, figura3_nos_memoria.png, figura4_insercao_remocao.png")
