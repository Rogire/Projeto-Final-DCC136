#!/usr/bin/env python3

import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import seaborn as sns
from pathlib import Path

FILE = 'ExperimentoProjeto-Final-DCC136.xlsx'

OUT  = Path('../tests/graphs'); OUT.mkdir(exist_ok=True)
sns.set_theme(style='whitegrid', context='talk')
plt.rcParams['figure.dpi'] = 120
COR = {'DE': '#4C72B0', 'AG': '#DD8452'}

raw = pd.read_excel(FILE, sheet_name='Raw')
bks = pd.read_excel(FILE, sheet_name='BKS')

raw = raw.drop(columns=['BKS', 'gap_pct'], errors='ignore')
df  = raw.merge(bks, on='instancia', how='left')

df['gap_pct'] = 100.0 * (df['melhor_custo'] - df['bks']) / df['bks']

df['familia']  = df['instancia'].str.extract(r'^(CAB|TR)')[0]
df['nivel']    = df['instancia'].str.extract(r'-(High|Low)')[0]
df['beta']     = df['instancia'].str.extract(r'beta([\d.]+)')[0].astype(float)
df['cenarios'] = df['cenarios'].astype(int)
df['tag']      = df['familia'] + '-' + df['nivel']

ordem = ['CAB-High','CAB-Low','TR-High','TR-Low']
df['tag'] = pd.Categorical(df['tag'], categories=ordem, ordered=True)
df = df.sort_values(['tag','cenarios','beta','alg']).reset_index(drop=True)
df['rotulo'] = df['tag'].astype(str) + '-' + df['cenarios'].astype(str) + '-' + df['beta'].astype(str)

print('\n===== Resumo por algoritmo =====')
print(df.groupby('alg')[['gap_pct','tempo_s','avaliacoes']]
      .agg(['mean','median','std','min','max']).round(4))

resumo = df.pivot_table(index=['tag','cenarios','beta'], columns='alg',
                        values='gap_pct', aggfunc='mean').round(4)
resumo['delta_AG-DE'] = (resumo['AG'] - resumo['DE']).round(4)
print('\n===== Gaps médios por instância =====')
print(resumo)
resumo.to_csv(OUT/'resumo_gaps.csv')

fig, ax = plt.subplots(figsize=(9, 6))
sns.boxplot(data=df, x='alg', y='gap_pct', width=0.5, palette=COR, ax=ax)
sns.stripplot(data=df, x='alg', y='gap_pct', color='black',
              size=3.5, alpha=0.55, jitter=0.15, ax=ax)
for i, alg in enumerate(['DE','AG']):
    ax.hlines(df.loc[df['alg']==alg,'gap_pct'].mean(), i-0.3, i+0.3,
              colors='crimson', linestyles='--', lw=2,
              label='Média' if i==0 else None)
ax.set_title('Distribuição dos gaps (%) — DE vs AG')
ax.set_ylabel('Gap relativo ao BKS (%)'); ax.legend()
plt.savefig(OUT/'fig1_box_gap.png', bbox_inches='tight'); plt.close()

fig, axes = plt.subplots(1, 2, figsize=(14, 5.5))
for ax, fam in zip(axes, ['CAB','TR']):
    sub = (df[df['familia']==fam]
           .groupby(['alg','cenarios'])['gap_pct']
           .agg(['mean','std']).reset_index())
    for alg in ['DE','AG']:
        d = sub[sub['alg']==alg]
        ax.errorbar(d['cenarios'], d['mean'], yerr=d['std'],
                    marker='o', ms=8, capsize=5, lw=2,
                    color=COR[alg], label=alg)
    ax.set_title(f'Gap médio vs cenários — {fam}')
    ax.set_xlabel('Nº de cenários'); ax.set_ylabel('Gap médio (%)')
    ax.set_xticks([25,50,100]); ax.legend()
plt.savefig(OUT/'fig2_gap_cenarios.png', bbox_inches='tight'); plt.close()

mg = df.pivot_table(index=['tag','cenarios','beta'], columns='alg',
                    values='gap_pct', aggfunc='mean')
idx = sorted(mg.index.tolist(), key=lambda t:(ordem.index(t[0]), t[1], t[2]))
mg = mg.loc[idx]
labels = [f"{t}-{s}\nβ={b}" for (t,s,b) in idx]
x = np.arange(len(mg)); w = 0.4
fig, ax = plt.subplots(figsize=(16, 6))
ax.bar(x-w/2, mg['DE'], w, label='DE', color=COR['DE'])
ax.bar(x+w/2, mg['AG'], w, label='AG', color=COR['AG'])
ax.set_xticks(x); ax.set_xticklabels(labels, rotation=90, fontsize=8)
ax.set_ylabel('Gap médio (%)')
ax.set_title('Gap médio por instância — DE vs AG')
ax.legend(); ax.grid(axis='y', alpha=0.3)
plt.savefig(OUT/'fig3_gap_instancia.png', bbox_inches='tight'); plt.close()

fig, ax = plt.subplots(figsize=(10, 6))
for alg, mk in [('DE','o'),('AG','s')]:
    d = df[df['alg']==alg]
    ax.scatter(d['tempo_s'], d['gap_pct'], label=alg,
               color=COR[alg], marker=mk, alpha=0.75, s=55,
               edgecolors='black', linewidths=0.3)
ax.set_xscale('log')
ax.set_xlabel('Tempo (s, escala log)'); ax.set_ylabel('Gap (%)')
ax.set_title('Custo computacional × qualidade')
ax.legend(); ax.grid(alpha=0.3)
plt.savefig(OUT/'fig4_tempo_gap.png', bbox_inches='tight'); plt.close()

delta = (mg['AG'] - mg['DE']).values
cores = ['#2ca02c' if v<-1e-9 else ('#d62728' if v>1e-9 else '#7f7f7f') for v in delta]
fig, ax = plt.subplots(figsize=(16, 5))
ax.bar(range(len(delta)), delta, color=cores)
ax.axhline(0, color='black', lw=0.8)
ax.set_xticks(range(len(delta)))
ax.set_xticklabels(labels, rotation=90, fontsize=8)
ax.set_ylabel('Δ gap (AG − DE, %)')
ax.set_title('Ganho do AG sobre o DE — valores negativos = AG melhor')
plt.savefig(OUT/'fig5_delta.png', bbox_inches='tight'); plt.close()

wins = pd.Series({
    'AG melhor' : int((mg['AG'] < mg['DE'] - 1e-9).sum()),
    'Empate'    : int(((mg['AG'] - mg['DE']).abs() <= 1e-9).sum()),
    'DE melhor' : int((mg['DE'] < mg['AG'] - 1e-9).sum()),
})
fig, ax = plt.subplots(figsize=(7, 5))
wins.plot(kind='bar', ax=ax, color=['#DD8452','#999999','#4C72B0'], width=0.6)
for i, v in enumerate(wins.values):
    ax.text(i, v+0.15, str(v), ha='center', fontweight='bold')
ax.set_ylabel('Nº de instâncias')
ax.set_title('Vitórias por instância (gap médio)')
ax.tick_params(axis='x', rotation=0)
plt.savefig(OUT/'fig6_wins.png', bbox_inches='tight'); plt.close()

fig, axes = plt.subplots(1, 2, figsize=(13, 5.5))
for ax, fam in zip(axes, ['CAB','TR']):
    sub = df[df['familia']==fam]
    sns.barplot(data=sub, x='beta', y='gap_pct', hue='alg',
                palette=COR, capsize=0.08, errorbar='sd', ax=ax)
    ax.set_title(f'Gap médio por β — {fam}')
    ax.set_ylabel('Gap (%)'); ax.set_xlabel('β')
plt.savefig(OUT/'fig7_beta.png', bbox_inches='tight'); plt.close()

heat = df.pivot_table(index='instancia', columns='alg',
                      values='gap_pct', aggfunc='mean').sort_index()
fig, ax = plt.subplots(figsize=(8, 12))
sns.heatmap(heat, annot=True, fmt='.3f', cmap='YlOrRd',
            cbar_kws={'label':'Gap (%)'}, ax=ax, linewidths=0.4)
ax.set_title('Gap médio (%) por instância e algoritmo')
plt.savefig(OUT/'fig8_heatmap.png', bbox_inches='tight'); plt.close()

best = df.loc[df.groupby('alg')['gap_pct'].idxmin()]
fig, ax = plt.subplots(figsize=(9, 6))
for _, row in best.iterrows():
    ax.scatter(row['tempo_s'], row['gap_pct'], s=220, marker='*',
               color=COR[row['alg']], edgecolors='black', zorder=5,
               label=f"{row['alg']} (melhor)")
    ax.annotate(row['instancia'], (row['tempo_s'], row['gap_pct']),
                fontsize=8, xytext=(5,5), textcoords='offset points')
ax.set_xscale('log')
ax.set_xlabel('Tempo (s, log)'); ax.set_ylabel('Gap (%)')
ax.set_title('Melhor solução encontrada por algoritmo')
ax.legend(); ax.grid(alpha=0.3)
plt.savefig(OUT/'fig9_melhores.png', bbox_inches='tight'); plt.close()

fig, ax = plt.subplots(figsize=(10, 5))
sns.boxplot(data=df, x='tag', y='gap_pct', hue='alg',
            palette=COR, ax=ax)
ax.set_title('Gap por família e porte da instância')
ax.set_ylabel('Gap (%)'); ax.set_xlabel('')
plt.savefig(OUT/'fig10_familia.png', bbox_inches='tight'); plt.close()

print(f'\nFiguras salvas em: {OUT.resolve()}')