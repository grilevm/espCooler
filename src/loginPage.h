String HTML_LOGIN = R"rawliteral(
<!DOCTYPE html>
<html lang='ru'>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Настройка Wi-Fi ESP32</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; }
        input, select, button { margin: 5px; padding: 8px; width: 200px; }
        button { background-color: #4CAF50; color: white; border: none; cursor: pointer; }
        button:hover { background-color: #45a049; }
        .status { margin-top: 20px; font-weight: bold; }
    </style>
</head>
<body>
    <h2>Настройка Wi-Fi для ESP32</h2>
    <form id="configForm">
        <label>Выберите Wi-Fi сеть:</label><br>
        <select id="ssid" required>
            <option value="">-- Сканирование сетей --</option>
        </select><br>
        <label>Пароль:</label><br>
        <input type="password" id="password" placeholder="Введите пароль"><br>
        <button type="submit">Подключиться</button>
    </form>
    <div id="status" class="status"></div>

    <script>
        // Загрузка списка сетей через API
        fetch('/networks')
            .then(response => response.json())
            .then(data => {
                const select = document.getElementById('ssid');
                select.innerHTML = '<option value="">-- Выберите сеть --</option>';
                data.forEach(net => {
                    const option = document.createElement('option');
                    option.value = net.ssid;
                    option.textContent = net.ssid + ' (' + net.rssi + ' dBm)';
                    select.appendChild(option);
                });
            })
            .catch(err => console.error('Ошибка загрузки сетей:', err));

        // Отправка формы через JSON
        document.getElementById('configForm').addEventListener('submit', function(e) {
            e.preventDefault();
            const ssid = document.getElementById('ssid').value;
            const password = document.getElementById('password').value;
            if (!ssid) {
                document.getElementById('status').innerHTML = 'Выберите сеть!';
                return;
            }

            const statusDiv = document.getElementById('status');
            statusDiv.innerHTML = 'Подключение...';

            fetch('/connect', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ ssid: ssid, password: password })
            })
            .then(response => response.json())
            .then(data => {
                if (data.status === 'success') {
                    statusDiv.innerHTML = '✅ Подключено! ESP32 перезагрузится...';
                    setTimeout(() => { window.location.href = '/'; }, 2000);
                } else {
                    statusDiv.innerHTML = '❌ Ошибка: ' + (data.message || 'неверный пароль или сеть не найдена');
                }
            })
            .catch(err => {
                statusDiv.innerHTML = '❌ Ошибка соединения с ESP32';
                console.error(err);
            });
        });
    </script>
</body>
</html>
)rawliteral";