```
from flask import Flask, render_template, request, flash, redirect, url_for
import requests
# Database Config
DB_CONFIG = {
    'host': config.get('DB_HOST', 'localhost'),
    'user': config.get('DB_USER', 'root'),
    'password': config.get('DB_PASS', ''),
    'database': config.get('DB_NAME', 'laundry_db')
}

def get_db_connection():
    try:
        conn = mysql.connector.connect(**DB_CONFIG)
        return conn
    except mysql.connector.Error as err:
        print(f"Database Error: {err}")
        return None

@app.route('/', methods=['GET', 'POST'])
def index():
    if request.method == 'POST':
        trx = request.form.get('trx')
        nama = request.form.get('nama')
        harga = request.form.get('harga')
        layanan = request.form.get('layanan')

        if not trx or not nama or not harga or not layanan:
            flash('Harap isi semua kolom!', 'error')
            return redirect(url_for('index'))

        # 1. Simpan ke Database
        conn = get_db_connection()
        if conn:
            try:
                cursor = conn.cursor()
                query = "INSERT INTO transaksi (trx, nama, layanan, harga) VALUES (%s, %s, %s, %s)"
                cursor.execute(query, (trx, nama, layanan, harga))
                conn.commit()
                cursor.close()
                conn.close()
            except mysql.connector.Error as err:
                flash(f'Gagal menyimpan ke database: {err}', 'error')
                return redirect(url_for('index'))
        else:
            flash('Gagal terhubung ke database!', 'error')
            return redirect(url_for('index'))

        # 2. Kirim ke Printer Server
        try:
            payload = {'trx': trx, 'nama': nama, 'harga': harga, 'layanan': layanan}
            response = requests.get(PRINTER_SERVER_URL, params=payload, timeout=2)
            
            if response.status_code == 200:
                flash(f'Transaksi {trx} berhasil disimpan dan dicetak!', 'success')
            else:
                flash('Data tersimpan, tapi Printer Server merespon error.', 'error')
                
        except requests.exceptions.ConnectionError:
            flash('Data tersimpan, tapi gagal terhubung ke Printer Server.', 'error')
        except Exception as e:
            flash(f'Data tersimpan, tapi terjadi kesalahan printer: {e}', 'error')

        return redirect(url_for('index'))

    return render_template('index.html')

if __name__ == '__main__':
    print(f"Starting Flask App on port {APP_PORT}...")
    app.run(debug=True, port=APP_PORT)
```