import pandas as pd
import binance
from binance.client import Client
import datetime
import os
from os import path
import schedule
import time

# YOUR API KEYS HERE
api_key = "Ovb7gHtqZD49dJvTBDlkiYPttUDU77l5qgzFuHV4zznzpqu4vK9X0f4vHhkaPOmf"    #Enter your own API-key here
api_secret = "dtc4qzhLr4KSl7WUZ1XwcsqafyN4CNVz0SLsd5YNDylMSU9q3mfTdH5UxrvR9VNn" #Enter your own API-secret here

binance_client = Client(api_key=api_key, api_secret=api_secret)

klines = binance_client.futures_historical_klines(
    symbol='BTCUSDT',
    interval=Client.KLINE_INTERVAL_1MINUTE,
    start_str='1 Aug, 2021',
    end_str='2 Aug, 2021'
)

data = pd.DataFrame(
    klines,
    columns = ['timestamp', 'open', 'high', 'low', 'close', 'volume', 'close_time', 'quote_av', 'trades', 'tb_base_av', 'tb_quote_av', 'ignore']
)

print(data.tail())