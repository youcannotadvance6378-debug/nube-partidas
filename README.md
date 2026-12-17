# Nube Partidas (prototipo 0.5)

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

## 4. Usar (0.5)
La app muestra los juegos como tarjetas. Se usa con botones o tocando el GamePad.

| Control | Accion |
|---|---|
| A / tocar | Abrir un juego; en su ficha, subir o descargar |
| B | Volver o cancelar |
| L / R | Ver las copias de la SD o las de Drive |
| X | Actualizar la lista |
| Y | Subir todas las copias de la SD (omite las que ya estan) |
| - | Olvidar la cuenta |
| HOME | Salir |

Cada juego tiene su carpeta dentro de **Nube Partidas** en Drive. Los iconos se leen
de los juegos instalados (sin escribir en la consola).

Las copias se hacen y se restauran con SaveMii (version de w3irDv). Una descarga va a una
ranura libre, sin sobrescribir ninguna. La sesion se guarda en
`wiiu/apps/nube-partidas/sesion.txt`. **No lo compartas.**

## English

Nube Partidas is a free, open-source Wii U homebrew app for backing up game saves to your own Google Drive, with no third-party server. It is an early prototype: it uploads SaveMii backups and downloads them into a free SaveMii slot, so you can restore them with SaveMii.
