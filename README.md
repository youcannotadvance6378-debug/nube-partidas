# Nube Partidas (prototipo 0.6)

Sube a tu Google Drive las copias de SaveMii y las descarga a una ranura libre. No modifica las partidas de la consola.

## 1. Credencial de Google
1. En https://console.cloud.google.com crea un proyecto y activa **Google Drive API**.
2. Configura la pantalla de consentimiento (externa) y agrega tu correo como usuario de prueba.
3. Crea un ID de cliente OAuth de tipo **TV y dispositivos de entrada limitada**.

## 2. Compilar en GitHub
1. Crea un repositorio y sube todo el contenido de esta carpeta, incluida `.github`.
2. En la pestana **Actions**, abre la ejecucion y descarga `nube-partidas-sd`.

## 3. Copiar a la SD
1. Copia la carpeta `wiiu` descargada a la raiz de la SD.
2. En `wiiu/apps/nube-partidas/` crea `credenciales.txt` con dos lineas:
   el ID de cliente y el secreto. **No subas ese archivo a GitHub.**

## 4. Usar (0.6)
La app muestra los juegos como tarjetas. Se usa con botones o tocando el GamePad.

| Control | Accion |
|---|---|
| A / tocar | Abrir un juego; en su ficha, subir o descargar |
| B | Volver o cancelar |
| L / R | Ver las copias de la SD o las de Drive |
| X | Actualizar la lista |
| Y | Subir todas las copias de la SD (omite las que ya estan) |
| - | Olvidar la cuenta |
| + / tocar el idioma | Elegir idioma |
| HOME | Salir |

Cada juego tiene su carpeta dentro de **Nube Partidas** en Drive. Los iconos se leen
de los juegos instalados (sin escribir en la consola).

Las copias se hacen y se restauran con SaveMii (version de w3irDv). Una descarga va a una
ranura libre, sin sobrescribir ninguna. La sesion se guarda en
`wiiu/apps/nube-partidas/sesion.txt`. **No lo compartas.**

## English

Nube Partidas is a free, open-source Wii U homebrew app that backs up SaveMii game saves to your own Google Drive, with no third-party server. Requires Aroma and [SaveMii](https://github.com/w3irDv/savemii).

Languages: English, Español, Português, Français, Deutsch, Italiano, Nederlands, Русский, 日本語, 简体中文, 繁體中文, 한국어. The app follows the console language; press + to change it.

### Setup
1. In [Google Cloud Console](https://console.cloud.google.com), create a project and enable the **Google Drive API**.
2. Set up the OAuth consent screen (External). Add yourself as a test user, or publish the app to avoid signing in again every 7 days.
3. Create an OAuth client of type **TVs and Limited Input devices**.
4. Copy the `wiiu` folder from the download to the root of your SD card.
5. In `wiiu/apps/nube-partidas/`, create `credenciales.txt`: client ID on line 1, client secret on line 2.

Never share `credenciales.txt` or `sesion.txt`.

### Use
A: open / upload / download. L/R: SD or Drive. Y: upload all. X: refresh. -: forget account. +: language.
Downloads go to a free SaveMii slot; restore them with SaveMii. Nothing on the console is overwritten by this app.
