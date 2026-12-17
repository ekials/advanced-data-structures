import os
import sys
import glob
import json
import platform
import numpy as np
import pandas as pd
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from sklearn.metrics import silhouette_score, adjusted_rand_score
from sklearn.neighbors import NearestNeighbors
from sklearn.decomposition import PCA
from sklearn.manifold import TSNE
from sklearn.cluster import DBSCAN

raiz = os.path.dirname(os.path.abspath(__file__))
salida_graficas = os.path.join(raiz, 'graficas')
salida_resultados = os.path.join(raiz, 'resultados')
os.makedirs(salida_graficas, exist_ok=True)
os.makedirs(salida_resultados, exist_ok=True)

AZUL = '#257de0'
MORADO = '#8e44ad'
GRIS = '#c9c9c9'
TEXTO = '#333333'
PALETA = ['#257de0', '#8e44ad', '#00b894', '#f2a600', '#ee7fac', '#008a17', '#6a4ce2', '#ec4647',
          '#1757ac', '#c39bd3', '#00806a', '#9c6b00', '#b0386b', '#5a8f00', '#3d2a9c', '#a32021']

plt.rcParams.update({
    'font.size': 9, 'axes.edgecolor': '#999999', 'axes.labelcolor': TEXTO, 'xtick.color': TEXTO,
    'ytick.color': TEXTO, 'axes.spines.top': False, 'axes.spines.right': False,
    'axes.grid': True, 'grid.color': '#e6e6e6', 'grid.linewidth': 0.6, 'savefig.dpi': 170,
    'savefig.bbox': 'tight', 'legend.frameon': False
})


def leer_tiempos(tipo):
    t = pd.read_csv(os.path.join(raiz, tipo, f'tiempos_{tipo}.csv'))
    t['ms_std'] = np.nan
    return t, 1


def colores(et):
    c = np.empty(len(et), dtype=object)
    c[:] = GRIS
    for i, e in enumerate(sorted(set(et) - {-1})):
        c[et == e] = PALETA[i % len(PALETA)]
    return c


def dibujar(ax, z, et, titulo):
    m = et == -1
    ax.scatter(z[m, 0], z[m, 1], s=3, c=GRIS, linewidths=0)
    ax.scatter(z[~m, 0], z[~m, 1], s=3, c=list(colores(et)[~m]), linewidths=0)
    ax.set_title(titulo, fontsize=8, color=TEXTO)
    ax.set_xticks([])
    ax.set_yticks([])
    ax.grid(False)


clasico, rep_c = leer_tiempos('clasico')
kdtree, rep_k = leer_tiempos('kdtree')
tabla = clasico.rename(columns={'ms': 'ms_clasico', 'ms_std': 'std_clasico'}).merge(
    kdtree.rename(columns={'ms': 'ms_kdtree', 'ms_std': 'std_kdtree', 'clusters': 'clusters_kd', 'outliers': 'outliers_kd'}),
    on=['dataset', 'eps', 'minPts'])
tabla['aceleracion'] = tabla.ms_clasico / tabla.ms_kdtree
tabla['mismos_resultados'] = (tabla.clusters == tabla.clusters_kd) & (tabla.outliers == tabla.outliers_kd)

filas = []
proyecciones = {}
for nombre, archivo in [('cluto2d.csv', 'clusters_cluto2d.csv'), ('letter16d.csv', 'clusters_letter16d.csv')]:
    df = pd.read_csv(os.path.join(raiz, 'kdtree', archivo))
    cols_x = [c for c in df.columns if c.startswith('x')]
    cols_cfg = [c for c in df.columns if c.startswith('eps=')]
    x = df[cols_x].to_numpy()
    x_original = pd.read_csv(os.path.join(raiz, 'kdtree', nombre)).to_numpy()
    for c in cols_cfg:
        eps = float(c.split()[0].split('=')[1])
        mp = int(c.split()[1].split('=')[1])
        et = df[c].to_numpy()
        m = et != -1
        sil = silhouette_score(x[m], et[m]) if len(set(et[m])) >= 2 else float('nan')
        sk = DBSCAN(eps=eps, min_samples=mp).fit(x_original).labels_
        filas.append({'dataset': nombre, 'eps': eps, 'minPts': mp,
                      'silueta': sil, 'ruido_pct': 100 * (~m).mean(),
                      'ari_sklearn': adjusted_rand_score(sk, et),
                      'ruido_igual_sklearn': bool(((sk == -1) == (et == -1)).all())})
        print(filas[-1])
    proyecciones[nombre] = (x, df, cols_cfg)

calidad = pd.DataFrame(filas)
tabla = tabla.merge(calidad, on=['dataset', 'eps', 'minPts'])
tabla.to_csv(os.path.join(salida_resultados, 'tabla_resultados.csv'), index=False)
print(tabla.to_string())

fig, axs = plt.subplots(1, 2, figsize=(9, 3.3))
for ax, (nombre, k, eps) in zip(axs, [('cluto2d.csv', 20, 12), ('letter16d.csv', 20, 3.5)]):
    x = proyecciones[nombre][0]
    d, _ = NearestNeighbors(n_neighbors=k).fit(x).kneighbors(x)
    kd = np.sort(d[:, -1])
    ax.plot(kd, color=AZUL, lw=2)
    ax.axhline(eps, color=MORADO, lw=1.2, ls='--')
    ax.text(len(kd) * 0.03, eps, f' eps = {eps}', va='bottom', color=TEXTO, fontsize=8)
    ax.set_ylim(0, np.percentile(kd, 99.5) * 1.3)
    ax.set_title(f'{nombre}, k = {k}', color=TEXTO)
    ax.set_xlabel('puntos ordenados')
    ax.set_ylabel(f'distancia al {k}-esimo vecino')
fig.tight_layout()
fig.savefig(os.path.join(salida_graficas, 'k_distancia.png'))
plt.close(fig)


def grilla(nombre, z, archivo):
    x, df, cols = proyecciones[nombre]
    eps_vals = sorted(set(float(c.split()[0].split('=')[1]) for c in cols))
    mp_vals = sorted(set(int(c.split()[1].split('=')[1]) for c in cols))
    fig, axs = plt.subplots(len(mp_vals), len(eps_vals), figsize=(3 * len(eps_vals), 2.8 * len(mp_vals)))
    for c in cols:
        eps = float(c.split()[0].split('=')[1])
        mp = int(c.split()[1].split('=')[1])
        f = tabla[(tabla.dataset == nombre) & (tabla.eps == eps) & (tabla.minPts == mp)].iloc[0]
        sil = 'n/a' if np.isnan(f.silueta) else f'{f.silueta:.2f}'
        et = df[c].to_numpy()
        dibujar(axs[mp_vals.index(mp), eps_vals.index(eps)], z, et,
                f'eps={eps:g}, minPts={mp}\n{f.clusters} clusters, ruido {f.ruido_pct:.1f}%, sil={sil}')
    fig.tight_layout()
    fig.savefig(os.path.join(salida_graficas, archivo))
    plt.close(fig)


grilla('cluto2d.csv', proyecciones['cluto2d.csv'][0], 'grilla_cluto2d.png')
x6 = proyecciones['letter16d.csv'][0]
pca6 = PCA(n_components=2, random_state=0).fit_transform(x6)
grilla('letter16d.csv', pca6, 'grilla_letter16d.png')

df6 = proyecciones['letter16d.csv'][1]
et = df6['eps=3.5 minPts=20'].to_numpy()
muestra = np.random.default_rng(0).choice(len(x6), 5000, replace=False)
tsne = TSNE(n_components=2, random_state=0, init='pca', perplexity=40).fit_transform(x6[muestra])
fig, axs = plt.subplots(1, 2, figsize=(8, 3.6))
dibujar(axs[0], pca6, et, 'PCA 2D  (eps=3.5, minPts=20)')
dibujar(axs[1], tsne, et[muestra], 't-SNE 2D  (eps=3.5, minPts=20, muestra de 5000)')
fig.tight_layout()
fig.savefig(os.path.join(salida_graficas, 'letter16d_proyecciones.png'))
plt.close(fig)

fig, axs = plt.subplots(1, 2, figsize=(11, 3.6))
for ax, nombre in zip(axs, ['cluto2d.csv', 'letter16d.csv']):
    t = tabla[tabla.dataset == nombre]
    pos = np.arange(len(t))
    ax.bar(pos - 0.2, t.ms_clasico, 0.38, color=MORADO, label='Clasico')
    ax.bar(pos + 0.2, t.ms_kdtree, 0.38, color=AZUL, label='KD-Tree')
    ax.set_xticks(pos)
    ax.set_xticklabels([f'{e:g}\n{m}' for e, m in zip(t.eps, t.minPts)], fontsize=7)
    ax.set_xlabel('eps / minPts')
    ax.set_ylabel('tiempo (ms)')
    ax.set_title(nombre, color=TEXTO)
    ax.legend(loc='upper left')
fig.tight_layout()
fig.savefig(os.path.join(salida_graficas, 'tiempos.png'))
plt.close(fig)

info = {'repeticiones_clasico': rep_c, 'repeticiones_kdtree': rep_k,
        'sistema': platform.platform(), 'procesador': platform.processor(),
        'python': platform.python_version(), 'compilador': sys.argv[1] if len(sys.argv) > 1 else '',
        'n_cluto2d': int(len(proyecciones['cluto2d.csv'][0])), 'n_letter16d': int(len(x6))}
json.dump(info, open(os.path.join(salida_resultados, 'info.json'), 'w'), indent=2)
print(info)
