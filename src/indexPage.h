String HTML_CONTENT = R"rawliteral(
<!DOCTYPE html>
<html lang='ru'>
<head>
    <meta charset='UTF-8'>
    <meta name='viewport' content='width=device-width, initial-scale=1.0'>
    <title>Управление климатом (ESP32)</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; font-family: 'Segoe UI', sans-serif; }
        body { background: linear-gradient(135deg, #1a2a6c, #2a3a7c); color: #fff; min-height: 100vh; padding: 20px; }
        .container { background-color: rgba(0, 0, 0, 0.7); border-radius: 20px; box-shadow: 0 15px 35px rgba(0,0,0,0.5); max-width: 800px; margin: 0 auto; padding: 40px; }
        h1 { font-size: 2.5rem; color: #4fc3f7; text-align: center; margin-bottom: 10px; }
        .dashboard { display: flex; flex-wrap: wrap; gap: 30px; margin: 40px 0; }
        .card { background: rgba(30,40,100,0.8); border-radius: 15px; padding: 30px; flex: 1; min-width: 300px; box-shadow: 0 10px 20px rgba(0,0,0,0.2); }
        .temperature-value { font-size: 4.5rem; font-weight: 700; text-align: center; margin: 20px 0; color: #4fc3f7; }
        .fan-status { font-size: 2.5rem; text-align: center; margin: 20px 0; padding: 10px; border-radius: 10px; }
        .fan-on { color: #4caf50; background-color: rgba(76,175,80,0.1); }
        .fan-off { color: #f44336; background-color: rgba(244,67,54,0.1); }
        .switch { position: relative; display: inline-block; width: 100px; height: 50px; }
        .switch input { opacity: 0; width: 0; height: 0; }
        .slider { position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background-color: #f44336; transition: .4s; border-radius: 50px; }
        .slider:before { position: absolute; content: ""; height: 42px; width: 42px; left: 4px; bottom: 4px; background-color: white; transition: .4s; border-radius: 50%; }
        input:checked + .slider { background-color: #4caf50; }
        input:checked + .slider:before { transform: translateX(50px); }
        .fan-icon { font-size: 2em; margin-right: 15px; }
        .fan-spinning { animation: spin 1s linear infinite; }
        @keyframes spin { 100% { transform: rotate(360deg); } }
        .status { text-align: center; margin-top: 20px; color: #aaa; }
        @media (max-width: 768px) { .dashboard { flex-direction: column; } .card { min-width: 100%; } }
    </style>
    <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.4.0/css/all.min.css">
</head>
<body>
    <div class="container">
        <h1><i class="fas fa-thermometer-half"></i> Климат-контроль ESP32</h1>
        <p style="text-align: center; color: #bbb;">Страница загружена непосредственно с микроконтроллера</p>
        
        <div class="dashboard">
            <div class="card">
                <div style="display: flex; align-items: center; margin-bottom: 20px;">
                    <div style="width: 60px; height: 60px; background: rgba(79,195,247,0.2); border-radius: 50%; display: flex; align-items: center; justify-content: center; margin-right: 20px;">
                        <i class="fas fa-thermometer-half" style="font-size: 28px; color: #4fc3f7;"></i>
                    </div>
                    <div style="font-size: 1.5rem; font-weight: 600;">Температура</div>
                </div>
                <div class="temperature-value" id="temperature">--<span style="font-size: 2rem; color: #aaa;">°C</span></div>
            </div>
            
            <div class="card">
                <div style="display: flex; align-items: center; margin-bottom: 20px;">
                    <div style="width: 60px; height: 60px; background: rgba(79,195,247,0.2); border-radius: 50%; display: flex; align-items: center; justify-content: center; margin-right: 20px;">
                        <i class="fas fa-fan fan-icon" id="fan-icon"></i>
                    </div>
                    <div style="font-size: 1.5rem; font-weight: 600;">Вентилятор</div>
                </div>
                <div class="fan-status fan-off" id="fan-status">--</div>
                <div style="text-align: center; margin-top: 30px;">
                    <div style="font-size: 1.3rem; margin-bottom: 20px; color: #ddd;">Управление</div>
                    <label class="switch">
                        <input type="checkbox" id="fan-switch">
                        <span class="slider"></span>
                    </label>
                    <div style="display: flex; justify-content: space-between; margin-top: 10px; font-size: 1.1rem; font-weight: 600;">
                        <span style="color: #f44336;">ВЫКЛ</span>
                        <span style="color: #4caf50;">ВКЛ</span>
                    </div>
                </div>
            </div>
        </div>
        
        <div class="status" id="update-status">Ожидание данных...</div>
        <footer style="text-align: center; margin-top: 40px; color: #aaa; font-size: 0.9rem; border-top: 1px solid rgba(255,255,255,0.1); padding-top: 20px;">
            <p>ESP32 Веб-сервер | IP: %ESP_IP% | Обновлено: <span id="update-time">--:--</span></p>
        </footer>
    </div>

    <script>
        const UPDATE_INTERVAL = 2000; // Обновлять каждые 2 секунды
        
        function updateDisplay(data) {
            // Обновление температуры
            document.getElementById('temperature').innerHTML = data.temperature.toFixed(1) + '<span style="font-size: 2rem; color: #aaa;">°C</span>';
            
            // Обновление состояния вентилятора
            const isFanOn = data.fan;
            document.getElementById('fan-switch').checked = isFanOn;
            const fanStatusEl = document.getElementById('fan-status');
            const fanIconEl = document.getElementById('fan-icon');
            
            if (isFanOn) {
                fanStatusEl.textContent = 'ВКЛ';
                fanStatusEl.className = 'fan-status fan-on';
                fanIconEl.classList.add('fan-spinning');
            } else {
                fanStatusEl.textContent = 'ВЫКЛ';
                fanStatusEl.className = 'fan-status fan-off';
                fanIconEl.classList.remove('fan-spinning');
            }
            
            // Обновление времени
            const now = new Date();
            document.getElementById('update-time').textContent = now.toLocaleTimeString('ru-RU');
            document.getElementById('update-status').textContent = 'Данные обновлены';
            document.getElementById('update-status').style.color = '#4caf50';
        }
        
        // Функция запроса данных
        async function fetchData() {
            try {
                const response = await fetch('/data');
                if (!response.ok) throw new Error('Ошибка сети');
                const data = await response.json();
                updateDisplay(data);
            } catch (error) {
                console.error('Ошибка:', error);
                document.getElementById('update-status').textContent = 'Ошибка получения данных';
                document.getElementById('update-status').style.color = '#f44336';
            }
        }
        
        // Функция отправки команды вентилятору
        async function sendFanCommand(state) {
            try {
                const command = state ? 'on' : 'off';
                const response = await fetch(`/fan?state=${command}`);
                if (!response.ok) throw new Error('Ошибка команды');
            } catch (error) {
                console.error('Ошибка:', error);
                alert('Не удалось отправить команду');
            }
        }
        
        // Обработчик переключателя
        document.getElementById('fan-switch').addEventListener('change', function() {
            sendFanCommand(this.checked);
        });
        
        // Периодический опрос
        setInterval(fetchData, UPDATE_INTERVAL);
        
        // Первый запрос
        fetchData();
    </script>
</body>
</html>
)rawliteral";