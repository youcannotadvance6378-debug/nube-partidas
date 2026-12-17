#include "i18n.h"

// Cada fila: es, en, pt, fr, de, it, nl, ru, ja, zh, zht, ko. La primera columna es la clave.
static const char* const TABLE[][LANGUAGES] = {
    {"En la SD", "On SD", "No SD", "Sur la SD", "Auf SD", "Su SD", "Op SD", "На SD", "SDカード", "SD卡", "SD卡", "SD 카드"},
    {"En Drive", "On Drive", "No Drive", "Sur Drive", "In Drive", "Su Drive", "Op Drive", "В Drive", "ドライブ", "云端硬盘", "雲端硬碟", "드라이브"},
    {"{n} copia", "{n} backup", "{n} cópia", "{n} sauvegarde", "{n} Backup", "{n} copia", "{n} back-up", "Копий: {n}", "バックアップ {n}件", "{n} 个备份", "{n} 個備份", "백업 {n}개"},
    {"{n} copias", "{n} backups", "{n} cópias", "{n} sauvegardes", "{n} Backups", "{n} copie", "{n} back-ups", "Копий: {n}", "バックアップ {n}件", "{n} 个备份", "{n} 個備份", "백업 {n}개"},
    {"Página {n} de {total}", "Page {n} of {total}", "Página {n} de {total}", "Page {n} sur {total}", "Seite {n} von {total}", "Pagina {n} di {total}", "Pagina {n} van {total}", "Стр. {n} из {total}", "{n} / {total} ページ", "第 {n} / {total} 页", "第 {n} / {total} 頁", "{n} / {total} 페이지"},
    {"B  Volver", "B  Back", "B  Voltar", "B  Retour", "B  Zurück", "B  Indietro", "B  Terug", "B  Назад", "B  もどる", "B  返回", "B  返回", "B  뒤로"},
    {"A  Descargar", "A  Download", "A  Baixar", "A  Télécharger", "A  Herunterladen", "A  Scarica", "A  Downloaden", "A  Скачать", "A  ダウンロード", "A  下载", "A  下載", "A  다운로드"},
    {"A  Subir a Drive", "A  Upload to Drive", "A  Enviar ao Drive", "A  Envoyer sur Drive", "A  Hochladen", "A  Carica su Drive", "A  Uploaden", "A  В Drive", "A  アップロード", "A  上传", "A  上傳", "A  업로드"},
    {"Y  Subir todo", "Y  Upload all", "Y  Enviar tudo", "Y  Tout envoyer", "Y  Alle hochladen", "Y  Carica tutto", "Y  Alles uploaden", "Y  Загрузить все", "Y  すべて送信", "Y  全部上传", "Y  全部上傳", "Y  모두 업로드"},
    {"A Abrir    L/R Lista    X Actualizar    - Olvidar cuenta    + Idioma", "A Open    L/R List    X Refresh    - Forget account    + Language", "A Abrir    L/R Lista    X Atualizar    - Esquecer conta    + Idioma", "A Ouvrir    L/R Liste    X Actualiser    - Oublier le compte    + Langue", "A Öffnen    L/R Liste    X Neu laden    - Konto vergessen    + Sprache", "A Apri    L/R Elenco    X Aggiorna    - Scorda account    + Lingua", "A Openen    L/R Lijst    X Vernieuwen    - Account vergeten    + Taal", "A Открыть    L/R Список    X Обновить    - Забыть аккаунт    + Язык", "A ひらく    L/R 切替    X 更新    - アカウント解除    + 言語", "A 打开    L/R 列表    X 刷新    - 移除账号    + 语言", "A 開啟    L/R 清單    X 重新整理    - 移除帳號    + 語言", "A 열기    L/R 목록    X 새로고침    - 계정 해제    + 언어"},
    {"Idioma", "Language", "Idioma", "Langue", "Sprache", "Lingua", "Taal", "Язык", "言語", "语言", "語言", "언어"},
    {"B  Cancelar", "B  Cancel", "B  Cancelar", "B  Annuler", "B  Abbrechen", "B  Annulla", "B  Annuleren", "B  Отмена", "B  キャンセル", "B  取消", "B  取消", "B  취소"},
    {"A / B  Continuar", "A / B  Continue", "A / B  Continuar", "A / B  Continuer", "A / B  Weiter", "A / B  Continua", "A / B  Doorgaan", "A / B  Далее", "A / B  つぎへ", "A / B  继续", "A / B  繼續", "A / B  계속"},
    {"A  Empezar      B  Cancelar", "A  Start      B  Cancel", "A  Iniciar      B  Cancelar", "A  Commencer      B  Annuler", "A  Start      B  Abbrechen", "A  Avvia      B  Annulla", "A  Starten      B  Annuleren", "A  Начать      B  Отмена", "A  開始      B  キャンセル", "A  开始      B  取消", "A  開始      B  取消", "A  시작      B  취소"},
    {"Falta la credencial", "Credentials missing", "Falta a credencial", "Identifiants manquants", "Zugangsdaten fehlen", "Credenziali mancanti", "Inloggegevens ontbreken", "Нет учетных данных", "認証情報がありません", "缺少凭据", "缺少憑證", "인증 정보 없음"},
    {"Revisa credenciales.txt en la SD:", "Check credenciales.txt on the SD card:", "Verifique credenciales.txt no SD:", "Vérifiez credenciales.txt sur la SD :", "credenciales.txt auf der SD prüfen:", "Controlla credenciales.txt sulla SD:", "Controleer credenciales.txt op de SD:", "Проверьте credenciales.txt на SD:", "SDのcredenciales.txtを確認：", "请检查SD卡上的 credenciales.txt：", "請檢查SD卡上的 credenciales.txt：", "SD의 credenciales.txt를 확인하세요:"},
    {"ID en la línea 1 y secreto en la 2.", "ID on line 1, secret on line 2.", "ID na linha 1 e segredo na 2.", "ID en ligne 1, secret en ligne 2.", "ID in Zeile 1, Secret in Zeile 2.", "ID alla riga 1, segreto alla 2.", "ID op regel 1, geheim op regel 2.", "ID в строке 1, секрет в строке 2.", "1行目にID、2行目にシークレット。", "第1行填ID，第2行填密钥。", "第1行填ID，第2行填密鑰。", "1행에 ID, 2행에 보안 비밀."},
    {"Entrando en tu cuenta...", "Signing in...", "Entrando na sua conta...", "Connexion au compte...", "Anmeldung...", "Accesso in corso...", "Aanmelden...", "Вход в аккаунт...", "ログイン中...", "正在登录...", "正在登入...", "로그인 중..."},
    {"Conectando con Google...", "Connecting to Google...", "Conectando ao Google...", "Connexion à Google...", "Verbindung mit Google...", "Connessione a Google...", "Verbinden met Google...", "Подключение к Google...", "Googleに接続中...", "正在连接 Google...", "正在連接 Google...", "Google에 연결 중..."},
    {"Vincula tu cuenta", "Link your account", "Vincule sua conta", "Associez votre compte", "Konto verknüpfen", "Collega il tuo account", "Koppel je account", "Привяжите аккаунт", "アカウントを連携", "关联账号", "連結帳號", "계정 연결"},
    {"En tu teléfono abre:", "On your phone, open:", "No celular, abra:", "Sur votre téléphone, ouvrez :", "Öffne auf dem Handy:", "Sul telefono apri:", "Open op je telefoon:", "Откройте на телефоне:", "スマホで開く：", "在手机上打开：", "在手機上開啟：", "휴대폰에서 여세요:"},
    {"y escribe este código:", "and enter this code:", "e digite este código:", "puis saisissez ce code :", "und gib diesen Code ein:", "e inserisci questo codice:", "en voer deze code in:", "и введите этот код:", "次のコードを入力：", "然后输入此代码：", "然後輸入此代碼：", "그리고 이 코드를 입력하세요:"},
    {"El código caducó.", "The code expired.", "O código expirou.", "Le code a expiré.", "Der Code ist abgelaufen.", "Il codice è scaduto.", "De code is verlopen.", "Срок действия кода истек.", "コードの期限が切れました。", "代码已过期。", "代碼已過期。", "코드가 만료되었습니다."},
    {"Cancelado", "Cancelled", "Cancelado", "Annulé", "Abgebrochen", "Annullato", "Geannuleerd", "Отменено", "キャンセルしました", "已取消", "已取消", "취소됨"},
    {"No se pudo completar", "Could not complete", "Não foi possível concluir", "Échec de l'opération", "Vorgang fehlgeschlagen", "Operazione non riuscita", "Niet gelukt", "Не удалось выполнить", "完了できませんでした", "操作失败", "操作失敗", "완료할 수 없습니다"},
    {"No hay copias de SaveMii en la SD.", "No SaveMii backups on the SD card.", "Não há backups do SaveMii no SD.", "Aucune sauvegarde SaveMii sur la SD.", "Keine SaveMii-Backups auf der SD.", "Nessun backup di SaveMii sulla SD.", "Geen SaveMii-back-ups op de SD.", "На SD нет копий SaveMii.", "SDにSaveMiiのバックアップがありません。", "SD卡上没有 SaveMii 备份。", "SD卡上沒有 SaveMii 備份。", "SD에 SaveMii 백업이 없습니다."},
    {"Pulsa X para buscar tus copias en Drive.", "Press X to find your backups on Drive.", "Aperte X para buscar seus backups no Drive.", "Appuyez sur X pour chercher sur Drive.", "X drücken, um Drive zu durchsuchen.", "Premi X per cercare le copie su Drive.", "Druk op X om Drive te doorzoeken.", "Нажмите X для поиска копий в Drive.", "Xでドライブを検索します。", "按 X 查找云端备份。", "按 X 尋找雲端備份。", "X를 눌러 드라이브를 검색하세요."},
    {"Buscando copias en Drive...", "Searching Drive...", "Buscando no Drive...", "Recherche sur Drive...", "Drive wird durchsucht...", "Ricerca su Drive...", "Drive doorzoeken...", "Поиск в Drive...", "ドライブを検索中...", "正在搜索云端硬盘...", "正在搜尋雲端硬碟...", "드라이브 검색 중..."},
    {"Todavía no hay copias en la carpeta Nube Partidas.", "No backups in the Nube Partidas folder yet.", "Ainda não há backups na pasta Nube Partidas.", "Aucune sauvegarde dans Nube Partidas.", "Noch keine Backups in Nube Partidas.", "Nessuna copia in Nube Partidas.", "Nog geen back-ups in Nube Partidas.", "В папке Nube Partidas пока нет копий.", "Nube Partidasにはまだありません。", "Nube Partidas 文件夹中还没有备份。", "Nube Partidas 資料夾中還沒有備份。", "Nube Partidas 폴더에 백업이 없습니다."},
    {"Comprimiendo...", "Compressing...", "Compactando...", "Compression...", "Komprimieren...", "Compressione...", "Comprimeren...", "Сжатие...", "圧縮中...", "正在压缩...", "正在壓縮...", "압축 중..."},
    {"Subiendo...", "Uploading...", "Enviando...", "Envoi...", "Hochladen...", "Caricamento...", "Uploaden...", "Загрузка...", "アップロード中...", "正在上传...", "正在上傳...", "업로드 중..."},
    {"Descargando...", "Downloading...", "Baixando...", "Téléchargement...", "Herunterladen...", "Download in corso...", "Downloaden...", "Скачивание...", "ダウンロード中...", "正在下载...", "正在下載...", "다운로드 중..."},
    {"Descarga completa", "Download complete", "Download concluído", "Téléchargement terminé", "Download fertig", "Download completato", "Download voltooid", "Скачивание завершено", "ダウンロード完了", "下载完成", "下載完成", "다운로드 완료"},
    {"Guardado en sd:/wiiu/backups/", "Saved to sd:/wiiu/backups/", "Salvo em sd:/wiiu/backups/", "Enregistré dans sd:/wiiu/backups/", "Gespeichert in sd:/wiiu/backups/", "Salvato in sd:/wiiu/backups/", "Opgeslagen in sd:/wiiu/backups/", "Сохранено в sd:/wiiu/backups/", "保存先：sd:/wiiu/backups/", "已保存到 sd:/wiiu/backups/", "已儲存到 sd:/wiiu/backups/", "저장 위치: sd:/wiiu/backups/"},
    {"Restáuralo con SaveMii desde esa ranura.", "Restore it with SaveMii from that slot.", "Restaure com o SaveMii a partir desse slot.", "Restaurez-la avec SaveMii depuis ce slot.", "Mit SaveMii aus diesem Slot wiederherstellen.", "Ripristinala con SaveMii da quello slot.", "Herstel hem met SaveMii vanuit dat slot.", "Восстановите через SaveMii из этого слота.", "そのスロットからSaveMiiで復元します。", "请用 SaveMii 从该槽位恢复。", "請用 SaveMii 從該欄位還原。", "SaveMii로 해당 슬롯에서 복원하세요."},
    {"Copia guardada", "Backup saved", "Backup salvo", "Sauvegarde envoyée", "Backup gesichert", "Copia salvata", "Back-up opgeslagen", "Копия сохранена", "保存しました", "备份已保存", "備份已儲存", "백업 저장됨"},
    {"Está en Nube Partidas, en la carpeta del juego.", "It is in Nube Partidas, in the game folder.", "Está em Nube Partidas, na pasta do jogo.", "Dans Nube Partidas, dossier du jeu.", "In Nube Partidas, im Ordner des Spiels.", "In Nube Partidas, nella cartella del gioco.", "In Nube Partidas, in de map van het spel.", "В Nube Partidas, в папке игры.", "Nube Partidas内のゲームフォルダにあります。", "位于 Nube Partidas 的游戏文件夹中。", "位於 Nube Partidas 的遊戲資料夾中。", "Nube Partidas의 게임 폴더에 있습니다."},
    {"Subir todo", "Upload all", "Enviar tudo", "Tout envoyer", "Alle hochladen", "Carica tutto", "Alles uploaden", "Загрузить все", "すべて送信", "全部上传", "全部上傳", "모두 업로드"},
    {"{n} copia en la SD.", "{n} backup on the SD card.", "{n} cópia no SD.", "{n} sauvegarde sur la SD.", "{n} Backup auf der SD.", "{n} copia sulla SD.", "{n} back-up op de SD.", "Копий на SD: {n}.", "SD内のバックアップ：{n}件", "SD卡上有 {n} 个备份。", "SD卡上有 {n} 個備份。", "SD에 백업 {n}개."},
    {"{n} copias en la SD.", "{n} backups on the SD card.", "{n} cópias no SD.", "{n} sauvegardes sur la SD.", "{n} Backups auf der SD.", "{n} copie sulla SD.", "{n} back-ups op de SD.", "Копий на SD: {n}.", "SD内のバックアップ：{n}件", "SD卡上有 {n} 个备份。", "SD卡上有 {n} 個備份。", "SD에 백업 {n}개."},
    {"Las que ya se subieron igual se omiten.", "Identical ones already uploaded are skipped.", "As idênticas já enviadas são ignoradas.", "Les copies identiques sont ignorées.", "Bereits gleiche Backups werden übersprungen.", "Le copie identiche vengono saltate.", "Identieke kopieën worden overgeslagen.", "Уже загруженные пропускаются.", "同じ内容は送信しません。", "已上传的相同备份将跳过。", "已上傳的相同備份將略過。", "이미 올린 동일한 백업은 건너뜁니다."},
    {"Revisando tu Drive...", "Checking your Drive...", "Verificando seu Drive...", "Vérification de Drive...", "Drive wird geprüft...", "Controllo di Drive...", "Drive controleren...", "Проверка Drive...", "ドライブを確認中...", "正在检查云端硬盘...", "正在檢查雲端硬碟...", "드라이브 확인 중..."},
    {"Copia {n} de {total}", "Backup {n} of {total}", "Backup {n} de {total}", "Copie {n} sur {total}", "Backup {n} von {total}", "Copia {n} di {total}", "Back-up {n} van {total}", "Копия {n} из {total}", "{n} / {total} 件目", "第 {n} / {total} 个", "第 {n} / {total} 個", "{n} / {total}번째"},
    {"Subidas: {n}", "Uploaded: {n}", "Enviados: {n}", "Envoyées : {n}", "Hochgeladen: {n}", "Caricate: {n}", "Geüpload: {n}", "Загружено: {n}", "送信：{n}", "已上传：{n}", "已上傳：{n}", "업로드: {n}"},
    {"Ya estaban: {n}", "Already there: {n}", "Já existiam: {n}", "Déjà présentes : {n}", "Schon vorhanden: {n}", "Già presenti: {n}", "Al aanwezig: {n}", "Уже были: {n}", "送信済み：{n}", "已存在：{n}", "已存在：{n}", "이미 있음: {n}"},
    {"Con error: {n}", "Failed: {n}", "Com erro: {n}", "En échec : {n}", "Fehler: {n}", "Con errori: {n}", "Mislukt: {n}", "С ошибкой: {n}", "失敗：{n}", "失败：{n}", "失敗：{n}", "실패: {n}"},
    {"Sin procesar: {n}", "Not processed: {n}", "Não processados: {n}", "Non traitées : {n}", "Nicht bearbeitet: {n}", "Non elaborate: {n}", "Niet verwerkt: {n}", "Не обработано: {n}", "未処理：{n}", "未处理：{n}", "未處理：{n}", "미처리: {n}"},
    {"Terminado", "Finished", "Concluído", "Terminé", "Fertig", "Finito", "Klaar", "Готово", "完了", "完成", "完成", "완료"},
    {"Cuenta olvidada", "Account removed", "Conta esquecida", "Compte oublié", "Konto entfernt", "Account rimosso", "Account vergeten", "Аккаунт забыт", "アカウントを解除しました", "已移除账号", "已移除帳號", "계정 해제됨"},
    {"La próxima vez se pedirá un código.", "A code will be requested next time.", "Na próxima vez será pedido um código.", "Un code sera demandé la prochaine fois.", "Beim nächsten Mal ist ein Code nötig.", "La prossima volta servirà un codice.", "De volgende keer is een code nodig.", "В следующий раз понадобится код.", "次回はコードが必要です。", "下次将需要输入代码。", "下次將需要輸入代碼。", "다음에는 코드가 필요합니다."},
    {"ranura", "slot", "slot", "slot", "Slot", "slot", "slot", "слот", "スロット", "槽位", "欄位", "슬롯"},
    {"lote", "batch", "lote", "lot", "Stapel", "gruppo", "reeks", "пакет", "一括", "批次", "批次", "일괄"},
    {"no se pudo leer", "could not read", "não foi possível ler", "lecture impossible", "nicht lesbar", "impossibile leggere", "kan niet lezen", "не удалось прочитать", "読み込めません", "无法读取", "無法讀取", "읽을 수 없음"},
    {"error al leer", "read error", "erro ao ler", "erreur de lecture", "Lesefehler", "errore di lettura", "leesfout", "ошибка чтения", "読み込みエラー", "读取错误", "讀取錯誤", "읽기 오류"},
    {"no queda espacio en la SD", "no space left on the SD card", "sem espaço no SD", "plus d'espace sur la SD", "kein Platz auf der SD", "spazio esaurito sulla SD", "geen ruimte op de SD", "нет места на SD", "SDの空き容量がありません", "SD卡空间不足", "SD卡空間不足", "SD 공간 부족"},
    {"no se pudo escribir en la SD", "could not write to the SD card", "não foi possível gravar no SD", "écriture sur la SD impossible", "Schreiben auf SD fehlgeschlagen", "impossibile scrivere sulla SD", "kan niet naar SD schrijven", "не удалось записать на SD", "SDに書き込めません", "无法写入SD卡", "無法寫入SD卡", "SD에 쓸 수 없음"},
    {"error al guardar en la SD", "error saving to the SD card", "erro ao salvar no SD", "erreur d'enregistrement sur la SD", "Fehler beim Speichern auf SD", "errore di salvataggio sulla SD", "fout bij opslaan op SD", "ошибка сохранения на SD", "SDへの保存エラー", "保存到SD卡出错", "儲存到SD卡出錯", "SD 저장 오류"},
    {"no se pudo crear el ZIP en la SD", "could not create the ZIP on the SD card", "não foi possível criar o ZIP no SD", "création du ZIP impossible", "ZIP konnte nicht erstellt werden", "impossibile creare lo ZIP", "kan ZIP niet maken", "не удалось создать ZIP", "ZIPを作成できません", "无法创建 ZIP", "無法建立 ZIP", "ZIP을 만들 수 없음"},
    {"error al escribir el ZIP", "error writing the ZIP", "erro ao gravar o ZIP", "erreur d'écriture du ZIP", "Fehler beim Schreiben des ZIP", "errore di scrittura dello ZIP", "fout bij schrijven van ZIP", "ошибка записи ZIP", "ZIPの書き込みエラー", "写入 ZIP 出错", "寫入 ZIP 出錯", "ZIP 쓰기 오류"},
    {"error al guardar el ZIP", "error saving the ZIP", "erro ao salvar o ZIP", "erreur d'enregistrement du ZIP", "Fehler beim Speichern des ZIP", "errore di salvataggio dello ZIP", "fout bij opslaan van ZIP", "ошибка сохранения ZIP", "ZIPの保存エラー", "保存 ZIP 出错", "儲存 ZIP 出錯", "ZIP 저장 오류"},
    {"la copia esta vacia", "the backup is empty", "o backup está vazio", "la sauvegarde est vide", "das Backup ist leer", "la copia è vuota", "de back-up is leeg", "копия пуста", "バックアップが空です", "备份为空", "備份是空的", "백업이 비어 있음"},
    {"carpeta no valida", "invalid folder", "pasta inválida", "dossier non valide", "ungültiger Ordner", "cartella non valida", "ongeldige map", "неверная папка", "無効なフォルダ", "文件夹无效", "資料夾無效", "잘못된 폴더"},
    {"copia demasiado grande", "backup too large", "backup grande demais", "sauvegarde trop grande", "Backup zu groß", "copia troppo grande", "back-up te groot", "копия слишком большая", "バックアップが大きすぎます", "备份过大", "備份過大", "백업이 너무 큼"},
    {"ZIP danado", "damaged ZIP", "ZIP danificado", "ZIP endommagé", "ZIP beschädigt", "ZIP danneggiato", "beschadigde ZIP", "ZIP поврежден", "ZIPが破損しています", "ZIP 已损坏", "ZIP 已損毀", "손상된 ZIP"},
    {"ZIP incompleto", "incomplete ZIP", "ZIP incompleto", "ZIP incomplet", "ZIP unvollständig", "ZIP incompleto", "onvolledige ZIP", "ZIP неполный", "ZIPが不完全です", "ZIP 不完整", "ZIP 不完整", "불완전한 ZIP"},
    {"el archivo descargado esta danado", "the downloaded file is damaged", "o arquivo baixado está danificado", "le fichier téléchargé est endommagé", "die Datei ist beschädigt", "il file scaricato è danneggiato", "het bestand is beschadigd", "скачанный файл поврежден", "ファイルが破損しています", "下载的文件已损坏", "下載的檔案已損毀", "다운로드한 파일이 손상됨"},
    {"no se pudo abrir el ZIP", "could not open the ZIP", "não foi possível abrir o ZIP", "ouverture du ZIP impossible", "ZIP nicht lesbar", "impossibile aprire lo ZIP", "kan ZIP niet openen", "не удалось открыть ZIP", "ZIPを開けません", "无法打开 ZIP", "無法開啟 ZIP", "ZIP을 열 수 없음"},
    {"no es un ZIP de Nube Partidas", "not a Nube Partidas ZIP", "não é um ZIP do Nube Partidas", "ce n'est pas un ZIP Nube Partidas", "kein Nube-Partidas-ZIP", "non è uno ZIP di Nube Partidas", "geen Nube Partidas-ZIP", "это не ZIP Nube Partidas", "Nube PartidasのZIPではありません", "不是 Nube Partidas 的 ZIP", "不是 Nube Partidas 的 ZIP", "Nube Partidas ZIP이 아님"},
    {"ZIP con contenido no admitido", "unsupported ZIP content", "conteúdo do ZIP não suportado", "contenu du ZIP non pris en charge", "nicht unterstützter ZIP-Inhalt", "contenuto ZIP non supportato", "niet-ondersteunde ZIP-inhoud", "неподдерживаемый ZIP", "対応していないZIPです", "ZIP 内容不受支持", "不支援的 ZIP 內容", "지원하지 않는 ZIP"},
    {"no se pudo crear la carpeta temporal", "could not create the temporary folder", "não foi possível criar a pasta temporária", "dossier temporaire impossible", "Temp-Ordner fehlgeschlagen", "impossibile creare la cartella temporanea", "kan tijdelijke map niet maken", "не удалось создать временную папку", "一時フォルダを作成できません", "无法创建临时文件夹", "無法建立暫存資料夾", "임시 폴더를 만들 수 없음"},
    {"la copia no indica de que juego es", "the backup does not say which game it is", "o backup não indica o jogo", "la sauvegarde n'indique pas le jeu", "Spiel im Backup nicht angegeben", "la copia non indica il gioco", "de back-up noemt geen spel", "в копии не указана игра", "ゲームを特定できません", "备份未注明游戏", "備份未註明遊戲", "게임 정보가 없는 백업"},
    {"no quedan ranuras libres", "no free slots left", "não há slots livres", "aucun slot libre", "keine freien Slots", "nessuno slot libero", "geen vrije slots", "нет свободных слотов", "空きスロットがありません", "没有空闲槽位", "沒有空欄位", "빈 슬롯 없음"},
    {"no se pudo crear la ranura", "could not create the slot", "não foi possível criar o slot", "création du slot impossible", "Slot konnte nicht erstellt werden", "impossibile creare lo slot", "kan slot niet maken", "не удалось создать слот", "スロットを作成できません", "无法创建槽位", "無法建立欄位", "슬롯을 만들 수 없음"},
    {"no se pudo iniciar curl", "network could not start", "falha ao iniciar a rede", "réseau indisponible", "Netzwerkstart fehlgeschlagen", "impossibile avviare la rete", "netwerk start niet", "сеть не запустилась", "ネットワークを開始できません", "无法启动网络", "無法啟動網路", "네트워크 시작 실패"},
    {"no se pudo iniciar la compresion", "compression could not start", "falha ao iniciar a compactação", "compression impossible", "Komprimierung fehlgeschlagen", "impossibile avviare la compressione", "comprimeren start niet", "не удалось начать сжатие", "圧縮を開始できません", "无法开始压缩", "無法開始壓縮", "압축을 시작할 수 없음"},
    {"no se pudo descomprimir", "could not decompress", "não foi possível descompactar", "décompression impossible", "Entpacken fehlgeschlagen", "impossibile decomprimere", "uitpakken mislukt", "не удалось распаковать", "解凍できません", "无法解压", "無法解壓縮", "압축을 풀 수 없음"},
};

static int current = EN;

void setLanguage(int language) { current = language >= 0 && language < LANGUAGES ? language : EN; }
int language() { return current; }

const char* languageName(int i) {
    static const char* const NAMES[LANGUAGES] = {"Español", "English", "Português", "Français", "Deutsch", "Italiano",
        "Nederlands", "Русский", "日本語", "简体中文", "繁體中文", "한국어"};
    return NAMES[i];
}

std::string tr(const std::string& text) {
    for (const auto& row : TABLE) {
        const std::string key = row[0];
        if (text == key) return row[current];
        // errores con un nombre de archivo detras
        if (text.size() > key.size() && text.compare(0, key.size() + 1, key + " ") == 0)
            return row[current] + text.substr(key.size());
    }
    return text;
}

static void replace(std::string& s, const std::string& what, const std::string& with) {
    size_t p = s.find(what);
    if (p != std::string::npos) s.replace(p, what.size(), with);
}

std::string tr(const std::string& text, int n, int total) {
    std::string s = tr(text);
    replace(s, "{n}", std::to_string(n));
    replace(s, "{total}", std::to_string(total));
    return s;
}

std::string localDetail(const std::string& detail) {
    std::string s = detail;
    if (s.compare(0, 6, "batch ") == 0) s.replace(0, 5, tr("lote"));
    else if (s.compare(0, 5, "lote ") == 0) s.replace(0, 4, tr("lote"));
    for (const char* word : {"slot ", "ranura "}) {
        size_t p = s.find(word);
        if (p != std::string::npos) {
            s.replace(p, std::string(word).size() - 1, tr("ranura"));
            break;
        }
    }
    return s;
}
