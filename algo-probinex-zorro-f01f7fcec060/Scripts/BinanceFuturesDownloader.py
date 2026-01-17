import pandas as pd
import binance
from binance.client import Client
import datetime
import os
from os import path
import time

# YOUR API KEYS HERE
api_key = "Ovb7gHtqZD49dJvTBDlkiYPttUDU77l5qgzFuHV4zznzpqu4vK9X0f4vHhkaPOmf"    #Enter your own API-key here
api_secret = "dtc4qzhLr4KSl7WUZ1XwcsqafyN4CNVz0SLsd5YNDylMSU9q3mfTdH5UxrvR9VNn" #Enter your own API-secret here

bclient = Client(api_key=api_key, api_secret=api_secret)

start_date = datetime.datetime.strptime('1 Jan 2015', '%d %b %Y')
today = datetime.datetime.today()

def binanceBarExtractor(symbol):
    print('Loading: ' + symbol)

    filename = 'C:\Algo_misc\CryptoHistory\csvFut\{}.csv'.format(symbol)

    exists = False
    start_date_l = start_date
    if path.exists(filename):
        exists = True
        fcsv = pd.read_csv(filename, float_precision='round_trip')
        bottom = fcsv.tail(1)
        last_time_ts = bottom.values[0][0]
        start_date_l = datetime.datetime.utcfromtimestamp(last_time_ts/1000.0)
        fcsv.drop(fcsv.tail(1).index, inplace=True)
        fcsv.set_index('close_time', inplace=True)
        #fcsv.set_index('timestamp', inplace=True)
        fcsv.to_csv(filename, float_format="%.8f")

    klines = bclient.futures_historical_klines(symbol, Client.KLINE_INTERVAL_1MINUTE, start_date_l.strftime("%d %b %Y %H:%M:%S"), today.strftime("%d %b %Y %H:%M:%S"), 1000)
    data = pd.DataFrame(klines, columns = ['timestamp', 'open', 'high', 'low', 'close', 'volume', 'close_time', 'quote_av', 'trades', 'tb_base_av', 'tb_quote_av', 'ignore'])
    data = data[['close_time', 'open', 'high', 'low', 'close', 'volume', 'timestamp', 'quote_av', 'trades', 'tb_base_av', 'tb_quote_av', 'ignore']]
    #data.set_index('timestamp', inplace=True)
    data.drop(data.tail(1).index, inplace=True)     # delete incomplete candle
    data.set_index('close_time', inplace=True)
    

    if exists:
        data.to_csv(filename, mode='a', header=False)
    else:
        data.to_csv(filename)

    print('finished!')

#def job():
#    binanceBarExtractor('BTCUSDT')
#    binanceBarExtractor('ETHUSDT')
#    binanceBarExtractor('LTCUSDT')
#    binanceBarExtractor('ADAUSDT')

#schedule.every().hour.at(":43").do(job)

#while True:
#    schedule.run_pending()
#    time.sleep(1)

if __name__ == '__main__':
    # Obviously replace BTCUSDT with whichever symbol you want from binance
    # Wherever you've saved this code is the same directory you will find the resulting CSV file

    binanceBarExtractor('BTCUSDT')
    binanceBarExtractor('ETHUSDT')
    binanceBarExtractor('LTCUSDT')
    binanceBarExtractor('ADAUSDT')
    binanceBarExtractor('BNBUSDT')
    binanceBarExtractor('XRPUSDT')

    binanceBarExtractor('SOLUSDT')
    binanceBarExtractor('LUNAUSDT')
    binanceBarExtractor('DOTUSDT')
    binanceBarExtractor('DOGEUSDT')
    binanceBarExtractor('AVAXUSDT')
    binanceBarExtractor('ATOMUSDT')
    binanceBarExtractor('MATICUSDT')
    binanceBarExtractor('LINKUSDT')
    binanceBarExtractor('NEARUSDT')
    binanceBarExtractor('UNIUSDT')
    binanceBarExtractor('ALGOUSDT')
    binanceBarExtractor('FTMUSDT')
    binanceBarExtractor('TRXUSDT')
    binanceBarExtractor('XLMUSDT')

    os.system('cmd /k "C:\\Users\\Administrator\\Zorro_aux\\Zorro.exe -run CsvToHistory_futures_custom"')
    print('finished!')