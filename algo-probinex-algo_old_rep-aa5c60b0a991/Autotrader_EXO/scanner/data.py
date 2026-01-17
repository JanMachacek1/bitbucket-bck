import sys
import time
from datetime import datetime
import pandas as pd
from ib_insync import *

amibroker_signal_path = 'C:/Autotrader/Signals/amb_signals_idr.csv'

try:
    signals = pd.read_csv(amibroker_signal_path, sep=',')

except ValueError as e:
    print(f'Chyba pri nacitani souboru se signaly. Beh skriptu bude ukoncen.')

# Add a new column to the signals dataframe
signals.insert(3, 'Open', '', True)

number_of_positions = 10
number_of_signals = len(signals.index)

# check the length and drop rows exceeding max number of positions
if number_of_signals > number_of_positions:
    signals = signals.drop(range(number_of_positions, number_of_signals))

tickers = signals['Ticker'].tolist()

#sys.exit("Finished.")

print('Connecting to IB API ...')
ib = IB()
ib.connect('127.0.0.1', 7497, clientId=12)
print('Connected!')

for ticker in tickers:
    contract = Stock(ticker, 'SMART', 'USD', primaryExchange='NASDAQ')

    try:
        ib.reqHeadTimeStamp(contract, whatToShow='TRADES', useRTH=True)

        bars = ib.reqHistoricalData(
            contract,
            endDateTime='',
            durationStr='1 D',
            barSizeSetting='1 day',
            whatToShow='TRADES',
            useRTH=True,
            formatDate=1)

        # convert bars object to pandas dataframe
        data = util.df(bars)
        print(data)
        
        # find the ticker index
        idx = signals.index[signals['Ticker'] == ticker].tolist()
        # update the signals dataframe with the opening price
        signals.at[idx[0], 'Open'] = data['open'].iloc[0]

    except ValueError as e:
        print(f'Chyba behem cteni hist. dat z IB pro akcii {ticker}')

print('Disconnecting from IB API ...')
ib.disconnect()
print('Disconnected!')

date_today = datetime.today().strftime('%m/%d/%Y')
archive_date = datetime.today().strftime('%Y%m%d')
signals['Date'] = date_today
signals['Price'] = signals['Close'] - signals['ATR']

print(signals)

'''
print('Dumping signals ...')
autotrader_signal_path = 'C:/Users/Admin/Desktop/Autotrader 1.5/data/idr.csv'
autotrader_archive_path = f'C:/Users/Admin/Desktop/Autotrader 1.5/data/_archive/{archive_date}_idr.csv'
signals.to_csv(autotrader_signal_path, sep=',', encoding='utf-8', index=False)
# archive the same CSV with todays date
signals.to_csv(autotrader_archive_path, sep=',', encoding='utf-8', index=False)
print('All done.')
'''