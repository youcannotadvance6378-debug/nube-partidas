# Nube Partidas (prototipo 0.1)

Vincula Google Drive con un codigo y sube un ZIP de prueba. Todavia no toca tus partidas.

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

## 4. Probar
Abre **Nube Partidas** desde el menu de Aroma y sigue las instrucciones.
El resultado aparece en "Mi unidad" como `wiiu-prueba-FECHA.zip`.

## English

Nube Partidas is a free, open-source Wii U homebrew app for backing up game saves to your own Google Drive, with no third-party server. It is an early prototype: it currently links your Google account and uploads a test ZIP file. Real save backup and restore are planned.
