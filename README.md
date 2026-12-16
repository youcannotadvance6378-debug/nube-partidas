# Nube Partidas (prototipo 0.2)

Sube a tu Google Drive las copias que SaveMii guarda en la SD. No modifica tus partidas.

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

## 4. Usar (0.2)
1. Haz la copia con SaveMii (version de w3irDv). Queda en `sd:/wiiu/backups`.
2. Abre **Nube Partidas**, elige la copia y pulsa A.
3. La primera vez, vincula tu cuenta con el codigo que aparece.
4. El ZIP queda en la carpeta **Nube Partidas** de tu Drive.

La sesion se guarda en `wiiu/apps/nube-partidas/sesion.txt`. **No lo compartas.**
Todavia no descarga ni restaura.

## English

Nube Partidas is a free, open-source Wii U homebrew app for backing up game saves to your own Google Drive, with no third-party server. It is an early prototype: it uploads SaveMii backups from the SD card. Restore is planned.
