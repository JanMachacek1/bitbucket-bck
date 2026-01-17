from datetime import datetime
import pandas as pd
from ib_insync import *


def us_gainers():
    sub = ScannerSubscription(
        numberOfRows = 25,
        aboveVolume = 500000,
        instrument= "STK",
        locationCode = "STK.US.MAJOR",
        scanCode = "TOP_PERC_GAIN"
    )
    return sub


def us_loosers():
    sub = ScannerSubscription(
        numberOfRows = 25,
        aboveVolume = 500000,
        instrument = "STK",
        locationCode = "STK.US.MAJOR",
        scanCode = "TOP_PERC_LOSE"
    )
    return sub


# Path to dump the signals
AUTOTRADER_SIGNAL_PATH = 'C:/Algo/Signals/atr_signals_exo.csv'

# R3000 constituents file
DATA_DIR = "C:/Algo/Autotrader_EXO/scanner/"
FILE_NAME = "r3000_constituents.txt"

# ROC parameter
ROC_TRESHOLD = 15

# Read the R3000 constituents file into pandas df
try:
    r3000_df = pd.read_csv(f"{DATA_DIR}{FILE_NAME}", header=None, sep=',', names=['Symbol'])

except ValueError as e:
    print(f'Chyba pri nacitani souboru se seznamem symbolu R3000. Beh skriptu bude ukoncen.')

print('Connecting to IB API ...')
ib = IB()
ib.connect('127.0.0.1', 7496, clientId=12)
print('Connected!')

scanDataGainers = ib.reqScannerData(us_gainers())
scanDataLoosers = ib.reqScannerData(us_loosers())

# create a complete list of both gainers and loosers
gainers = [sd.contractDetails.contract.symbol for sd in scanDataGainers]
loosers = [sd.contractDetails.contract.symbol for sd in scanDataLoosers]
gainers_loosers_list = gainers + loosers

# Remove duplicates by converting final list to set() and then set to list()
gainers_loosers_list = list(set(gainers_loosers_list))

# convert R3000 dataframe to list
r3000_tickers_list = r3000_df['Symbol'].to_list()

# match scanner result symbols with R3000 constituents
matches_list = list(set(gainers_loosers_list) & set(r3000_tickers_list))

ranks = pd.DataFrame(columns = ['Date','Ticker','Price','Prev_Close'])

for ticker in matches_list:
    contract = Stock(ticker, 'SMART', 'USD', primaryExchange='NASDAQ')

    try:
        ib.reqHeadTimeStamp(contract, whatToShow='TRADES', useRTH=True)

        bars = ib.reqHistoricalData(
            contract,
            endDateTime='',
            durationStr='2 D',
            barSizeSetting='1 day',
            whatToShow='TRADES',
            useRTH=True,
            formatDate=1)

        # convert bars object to pandas dataframe
        data = util.df(bars)
        
        # get data and insert new row to our ranking dataframe
        if (len(data) == 2):            
            date_str = data['date'].iloc[1].strftime("%m-%d-%Y")
            new_row = {'Date':date_str, 'Ticker':ticker, 'Price':round(data['close'].iloc[1], 2), 'Prev_Close':round(data['close'].iloc[0], 2)}
            ranks = ranks.append(new_row, ignore_index=True)

    except ValueError as e:
        print(f'Chyba behem cteni hist. dat z IB pro akcii {ticker}')

# disconnect from IB
print('Disconnecting from IB API ...')
ib.disconnect()

# calculate and sort by ROC
ranks['RoC'] = round(abs((ranks['Price'] - ranks['Prev_Close']) / ranks['Prev_Close'] * 100), 2)
ranks = ranks.sort_values(by='RoC', ascending=False)

# filter tickers with ROC higher than treshold
ranks_filtered = ranks[ranks['RoC'] > ROC_TRESHOLD]

# AUTOTRADER SIGNALS
print('Dumping ENTRY signals for Autotrader ...')
date_today = datetime.today().strftime('%Y%m%d')
ranks_filtered.to_csv(AUTOTRADER_SIGNAL_PATH, sep=',', encoding='utf-8', index=False)
print('All done!')