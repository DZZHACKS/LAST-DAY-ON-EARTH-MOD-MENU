ZUKE BR - RESSOURCES VISUELLES PETS
===================================
Les seules icones de pets embarquees depuis ce dossier sont :
  colors/<colorId>.png  (pastilles de couleur)
  breeds/<typeId>.png   (portraits/races)

IMPORTANT - PERKS
-----------------
Aucune icone de perk n'est embarquee. Les perks des chiens utilisent uniquement
les sprites de la version du jeu en cours, recuperes a l'execution via les
references IL2CPP. Si le sprite n'est pas disponible, le menu dessine une
patte neutre sans image PNG.

Pour regenerer les autres icones, lancer : python gen_pet_icons.py
Le script ignore volontairement tout dossier perks.
