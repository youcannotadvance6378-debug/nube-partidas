# Nube Partidas (prototipo 0.3)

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

## 4. Usar (0.3)
Subir:
1. Haz la copia con SaveMii (version de w3irDv). Queda en `sd:/wiiu/backups`.
2. Abre **Nube Partidas**, elige la copia y pulsa A.

Descargar:
1. Pulsa X para ver las copias de la carpeta **Nube Partidas** de tu Drive (100 como maximo).
2. Elige una y pulsa A. Se guarda en una ranura libre, sin sobrescribir ninguna.
3. Restaurala con SaveMii desde esa ranura.

La primera vez se vincula la cuenta con un codigo. La sesion se guarda en
`wiiu/apps/nube-partidas/sesion.txt`. **No lo compartas.**

## English

Nube Partidas is a free, open-source Wii U homebrew app for backing up game saves to your own Google Drive, with no third-party server. It is an early prototype: it uploads SaveMii backups and downloads them into a free SaveMii slot, so you can restore them with SaveMii.
