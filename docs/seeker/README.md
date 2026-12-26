# Télécommande Fuzz Seeker

Règle la pédale depuis un téléphone, en Bluetooth, avec l'interface du plugin (`plugin/`).

- **Android** : Chrome. **iPhone** : un navigateur Web Bluetooth comme Bluefy (Safari ne le permet pas).
- La page doit être servie en `https://`, par exemple avec GitHub Pages (branche au choix, dossier `/docs`) :
  l'adresse est alors `https://<compte>.github.io/OpenGP5/seeker/`.
- Essayer sans pédale : `python3 -m http.server --directory docs`, puis http://localhost:8000/seeker/?simulate
- Tests : `node --test docs/seeker/test/seeker.test.mjs`

Le bouton Tap règle le tempo (taper des noires) et recale le motif au premier pas à chaque appui.

Aspect : couleurs et tailles en haut de `index.html`, disposition et textes dans `layout.js`, bouton dans
`potentiometre.svg` (partagé avec le plugin). Le Bluetooth et le protocole viennent de `docs/remote/`, non modifié.
