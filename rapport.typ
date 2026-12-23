#let IMAGE_BOX_MAX_WIDTH = 120pt
#let IMAGE_BOX_MAX_HEIGHT = 50pt

#set document(author: "Adnan FAIZE", title: "Rapport TP Simplification")
#set text(lang: "fr")
#set par(justify: true, leading: 0.52em)

#set heading(numbering: "1.1")
#show heading: it => {
  if it.numbering != none {
    numbering(it.numbering, ..counter(heading).at(it.location()))
    h(1em)
    it.body
  } else {
    it.body
  }
  v(0.5em)
}

#set page(
  numbering: "1",
  number-align: center,
  header: context {
    let page-number = counter(page).get().at(0)
    if page-number > 1 {
      align(end)[
        #text(size: 12pt, weight: "regular")[Rapport TP Simplification]
      ]
    }
  },
  footer: context {
    let page-number = counter(page).get().at(0) - 1
    if page-number > 0 {
      line(length: 100%, stroke: 0.5pt)
      v(-2pt)
      text(size: 12pt, weight: "regular")[
        HAI714I
        #h(1fr)
        #page-number / #(counter(page).final().at(0) - 1)
        #h(1fr)
        2026-2027
      ]
    }
  },
)

#block[
  #box(height: IMAGE_BOX_MAX_HEIGHT, width: IMAGE_BOX_MAX_WIDTH)[
    #align(start + horizon)[
      #image("res/UM.svg")
    ]
  ]
  #h(1fr)
  #box(height: IMAGE_BOX_MAX_HEIGHT, width: IMAGE_BOX_MAX_WIDTH)[
    #align(center + horizon)[
      #image("res/FdS.png")
    ]
  ]
  #h(1fr)
  #box(height: IMAGE_BOX_MAX_HEIGHT, width: IMAGE_BOX_MAX_WIDTH)[
    #align(end + horizon)[
      #image("res/DI.png")
    ]
  ]
]

#v(1fr)

#align(center + horizon)[
  #text(size: 14pt, tracking: 2pt)[
    #smallcaps[
      HAI714I -- Modélisation
    ]
  ]
  #line(length: 100%, stroke: 0.5pt)
  #text(size: 20pt, weight: "bold")[Rapport TP Simplification]
  #line(length: 100%, stroke: 0.5pt)
]

#align(center + horizon)[
  Adnan FAIZE
]

#v(1fr)

#align(center + bottom)[
  Année 1 Master Informatique parcours IMAGINE
  #linebreak()
  2026 -- 2027
]

#pagebreak()

= Influence de la résolution sur la complexité du maillage

#figure(
  supplement: [Table],
  table(
    columns: 5,
    align: center + horizon,
    stroke: none,
    inset: (x: 8pt, y: 6pt),
    table.hline(stroke: 1pt),
    table.header(
      [*Résolution $R$*],
      [*Sommets initiaux*],
      [*Sommets finaux*],
      [*Faces initiales*],
      [*Faces finales*],
    ),
    table.hline(stroke: 0.5pt),
    [8],   [2503], [179],  [4968], [355],
    [16],  [2503], [686],  [4968], [1375],
    [32],  [2503], [1916], [4968], [3817],
    [64],  [2503], [2477], [4968], [4919],
    [128], [2503], [2502], [4968], [4966],
    table.hline(stroke: 1pt),
  ),
  caption: [Influence de la résolution sur la complexité du maillage.],
) <tab-complexite>

Les taux de réduction des sommets et des faces sont définis par :
$ rho_V = 1 - (|V_("simplifié")|) / (|V_("original")|), quad
  rho_F = 1 - (|F_("simplifié")|) / (|F_("original")|). $

#figure(
  supplement: [Table],
  table(
    columns: (auto, auto, auto, 1fr, 1fr, 1fr),
    align: center + horizon,
    stroke: none,
    inset: (x: 6pt, y: 6pt),
    table.hline(stroke: 1pt),
    table.header(
      [*Résolution $R$*],
      [*$rho_V$*],
      [*$rho_F$*],
      [*Faces dégénérées*],
      [*Faces dupliquées*],
      [*Temps moyen (ms)*],
    ),
    table.hline(stroke: 0.5pt),
    [8],   [0.9285], [0.9285], [4590], [23], [3.07],
    [16],  [0.7259], [0.7232], [3549], [44], [9.40],
    [32],  [0.2345], [0.2317], [1135], [16], [11.99],
    [64],  [0.0104], [0.0099], [49],   [0],  [13.86],
    [128], [0.0004], [0.0004], [2],    [0],  [12.18],
    table.hline(stroke: 1pt),
  ),
  caption: [Taux de réduction, filtrage des faces et temps moyens selon la résolution.],
) <tab-reduction-temps>

À faible résolution ($R = 8$), la réduction atteint 92.85~% sur les sommets et les faces (@tab-complexite et @tab-reduction-temps). En passant de $R = 8$ à $R = 16$, le nombre de sommets conservés est multiplié par 3.8 (proche de $2^2$, car une surface occupe typiquement $O(R^2)$ cellules), puis par 2.8 entre $R = 16$ et $R = 32$. À partir de $R = 64$, le maillage sature rapidement (98.96~% des sommets conservés), et pour $R = 128$ seuls deux sommets fusionnent (deux faces dégénérées supprimées).

= Analyse qualitative

La comparaison côte à côte et superposée entre les deux maillages met en évidence l’effet de $R$ :

- Perte des détails : à $R = 8$ et $R = 16$, le moyennage par centroïde lisse fortement les reliefs et courbures locales ; les détails réapparaissent nettement dès $R = 32$ et deviennent quasi identiques à $R = 64$–$128$.
- Structures fines : lorsque l’épaisseur locale est inférieure à la taille d’une cellule (ex. bout des oreilles sur `bunny.obj`), les faces opposées fusionnent, amincissant ou déformant ces zones à basse résolution.
- Silhouette : le déplacement vers les centroïdes provoque un léger rétrécissement (_shrinkage_) des zones convexes et un aspect facetté lié à la grille cartésienne pour $R = 8$–$16$.
- Petites composantes connexes : toute composante contenue dans une ou deux cellules voit ses triangles devenir dégénérés et disparaît entièrement après filtrage (effet observable uniquement si le maillage contient de petits îlots isolés).
- Triangles dégénérés et topologie : les faces dégénérées chutent fortement avec $R$ (de 4590 à 2). Les doublons culminent à $R = 16$ (44 contre 23 à $R = 8$, où la majorité des triangles s’effondrent directement en dégénérés), puis deviennent nuls dès $R = 64$. Enfin, le _vertex clustering_ ne garantit pas le maintien de la topologie (risque d’arêtes non-manifold ou d’auto-intersections à basse résolution).

#v(0.8em)

#grid(
  columns: (1fr, 1fr),
  column-gutter: 1.2em,
  row-gutter: 1.5em,
  align: top + center,
  [#figure(
    image("res/8.png"),
    caption: [Comparaison pour $R = 8$ (179 sommets, 355 faces, $rho_V = 0.9285$, $rho_F = 0.9285$).],
  ) <fig-r8>],
  [#figure(
    image("res/16.png"),
    caption: [Comparaison pour $R = 16$ (686 sommets, 1375 faces, $rho_V = 0.7259$, $rho_F = 0.7232$).],
  ) <fig-r16>],
  [#figure(
    image("res/32.png"),
    caption: [Comparaison pour $R = 32$ (1916 sommets, 3817 faces, $rho_V = 0.2345$, $rho_F = 0.2317$).],
  ) <fig-r32>],
  [#figure(
    image("res/64.png"),
    caption: [Comparaison pour $R = 64$ (2477 sommets, 4919 faces, $rho_V = 0.0104$, $rho_F = 0.0099$).],
  ) <fig-r64>],
  grid.cell(colspan: 2)[#figure(
    image("res/128.png", width: 50%),
    caption: [Comparaison pour $R = 128$ (2502 sommets, 4966 faces, $rho_V = 0.0004$, $rho_F = 0.0004$).],
  ) <fig-r128>],
)

= Complexité algorithmique et temps d’exécution

Avec $|V|$ sommets, $|F|$ faces et $K <= |V|$ cellules occupées :

- Boîte englobante : parcours linéaire en $O(|V|)$ temps et $O(1)$ mémoire.
- Regroupement (`cellToCluster`) : table de hachage (`std::unordered_map`) en $O(|V|)$ temps moyen et $O(K)$ espace occupé ($O(|V|)$ réservé).
- Centroïdes : deux passes en $O(|V| + K) = O(|V|)$.
- Reconstruction (`seenFaces`) : remplacement et tri de 3 indices en $O(1)$, détection de doublons par `std::unordered_set` en $O(1)$ moyen, soit $O(|F|)$ temps moyen et mémoire.

La complexité globale est donc de $O(|V| + |F|)$ en moyenne (pire cas théorique $O(|V|^2 + |F|^2)$ en cas de collisions massives). L’approche creuse évite de stocker les $R^3$ cellules (2~097~152 cellules pour $R = 128$, majoritairement vides).

Comme $|F| approx 2|V|$ sur un maillage surfacique (ici $4968 / 2503 approx 1.98$), le temps d’exécution évolue quasi linéairement en $|V|$ (hors effets de cache sur de très grands maillages). À $|V|$ fixé, le temps augmente d’abord avec $R$ (3.07~ms à $R = 8$ jusqu’à 13.86~ms à $R = 64$) car davantage de cellules $K$ et de faces survivent, générant plus d’insertions dans `seenFaces` et `simplifiedFaces`. Entre $R = 64$ et $R = 128$, le maillage étant presque saturé, l’écart observé (13.86~ms vs 12.18~ms) relève de légères fluctuations de mesure.

= Conclusion

Le _vertex clustering_ simplifie un maillage en temps moyen linéaire $O(|V| + |F|)$ grâce au hachage spatial et à un unique paramètre $R$. Ses principales limites restent la perte de détails fins, le léger rétrécissement des silhouettes à basse résolution et l’absence de garantie topologique.
