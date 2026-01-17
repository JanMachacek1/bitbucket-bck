from config.settings import *
from ib_insync import *
import numpy as np
import sqlite3
import pandas as pd
import datetime
import pandas_datareader as pdr


def getEOD_Yahoo(ticker):
    # alternativni nacteni EOD dat
    data = pdr.get_data_yahoo(ticker)
    data = data.tail(30)
    data = data.round(2)
    data = data.reset_index()
    data = data.rename(columns={'Date': 'date', 'Close': 'close', 'High': 'high', 'Open': 'open', 'Low': 'low', 'Volume': 'volume'})
    return data


def get_entrydate(ticker):
    """ ziskani datumu vstupu do pozice
    """
    entrydates_list = []

    ib = IB()
    ib.connect(setIB['IP'], setIB['port'], clientId = setIB['clientID'])
    fills = ib.fills()
    ib.disconnect()

    for fill in fills:
        if fill.contract.symbol == ticker:
            entrydates_list.append(str((fill.time).strftime('%Y-%m-%d')))
    if len(entrydates_list)>0:
        return(max(entrydates_list))
    else:
        conn = sqlite3.connect(setsql['dbpath'])
        df_fills = pd.read_sql_query("select *, Max(Id) from orders where ticker='" +ticker + "' group by ticker ", conn)
        entrydate = (df_fills['timestamp'].to_list())
        entrydate = entrydate[0][:10]
        return(entrydate)


def get_entryprice(ticker):
    """ ziskani ceny za jakou jsme vstupili do pozice
    """
    ib = IB()
    ib.connect(setIB['IP'], setIB['port'], clientId = setIB['clientID'])
    portfolio = ib.portfolio()
    ib.disconnect()

    pos = [(p.contract.symbol, p.contract.conId, p.position, p.marketPrice, p.averageCost, p.marketValue, p.unrealizedPNL) for p in portfolio]
    df_portfolio = pd.DataFrame(pos, columns=['ticker', 'contractId', 'position', 'marketPrice', 'averageCost', 'marketValue', 'unrealizedPNL'])

    df_port1 = df_portfolio[df_portfolio['ticker'].isin([ticker])]
    eprice = df_port1['averageCost'].iloc[0]

    return round(eprice, 2)


def getEOD_IB(ticker):
    """ ziskani ID dat z IB za poslednich 30 dnu
    """
    ib = IB()
    ib.connect(setIB['IP'], setIB['port'], clientId = setIB['clientID'])
    contract = Stock(ticker, 'SMART', 'USD', primaryExchange='NASDAQ')

    try:
        ib.reqHeadTimeStamp(contract, whatToShow='TRADES', useRTH=True)

        bars = ib.reqHistoricalData(
            contract,
            endDateTime='',
            durationStr='30 D',
            barSizeSetting='1 day',
            whatToShow='TRADES',
            useRTH=True,
            formatDate=1)

        data = util.df(bars)
        data['source'] = "IB"

    except ValueError as e:
        print("Chyba behem ziskani dat z IB pro ticker %s - stahuji cenu z Yahoo" %(ticker))
        data = getEOD_Yahoo(ticker)
        data['source'] = "YH"

    finally:
        ib.disconnect()

    return data


def MA5(ticker):
    """ vystup pokud trh uzavre nad MA(5)
    C>MA(5)
    """
    result = False
    length = 5

    try:
        # nacteni dat
        df = getEOD_IB(ticker)
        vclose = df['close'].iloc[-1]
        ma = df['close'].rolling(window=length).mean()
        vma = round(ma.iloc[-1], 2)

        # zjisteni zda je close nad MA
        if vclose > vma:
            result = True
    except:
        details = ('%s - chyba behem testovani vystupni podminky' % ticker)

    return result, details


def MA10(ticker):
    """ vystup pokud trh uzavre nad MA(5)
    C>MA(10)
    """
    result = False
    length = 10

    try:
        # nacteni dat
        df = getEOD_IB(ticker)
        vclose = df['close'].iloc[-1]
        ma = df['close'].rolling(window=length).mean()
        vma = round(ma.iloc[-1], 2)

        # zjisteni zda je close nad MA
        if vclose > vma:
            result = True
    except:
         details = ('%s - chyba behem testovani vystupni podminky' % ticker)

    return result, details

def FastShort(ticker, length=2):
    """ vystup pokud je den klesajici a soucasne nechceme byt v pozici dele nez 2 dny
    C>O Or ApplyStop(stopTypeNBar,stopModeBars, 2)
    """
    result = False

    try:
        #nacteni hodnot
        df = getEOD_IB(ticker)
        vclose = df['close'].iloc[-1]
        vopen = df['open'].iloc[-1]

        #zjisteni zda byl den klesajici
        if vclose < vopen:
            result = True

        #omezeni delky drzeni pozice
        edate = get_entrydate(ticker)                               #nacteme datum vstupu do pozice
        date_list = df['date'].tail(length).astype(str).tolist()    #nacteme do list datumy poslednich 3 obchodnich dnu

        if edate not in date_list:                                  # vystoupime pokud datum vstupu je mimo uvedene dny, tj. vstup byl drive
            result = True

        details = ('Test vystupu %s (%s) - close:%s(%s), open:%s, vstup:%s' % (ticker, result, vclose, df['source'].iloc[-1], vopen, edate))

    except:
        details = ('%s - chyba behem testovani vystupni podminky' % ticker)

    return result, details

def MopullLimit(ticker, length=3):
    """ vystup pokud trh uzavre vyse nez bylo nejvyssi close za posledni 3 dny
        exitSignal = C>Ref(HHV(C,3),-1)
    """
    result = False

    try:
        #nacteni hodnot
        df = getEOD_IB(ticker)
        vclose = df['close'].iloc[-1]
        df['Max'] = df['close'].rolling(window=length).max()     # v novem sloupci vypiseme nejvyssi close za posledni 3 dny
        df['Max-1'] = df.Max.shift()
        if vclose > df['Max-1'].iloc[-1]:
            result = True
    except:
        details = ('%s - chyba behem testovani vystupni podminky' % ticker)

    return result, details


def MopullLimit_PASL(ticker, length=3, palength=10):
    """ vystup pokud trh uzavre vyse nez bylo nejvyssi close za posledni 3 dny
        exitSignal = C>Ref(HHV(C,3),-1)
        nebo
        pokud bude zasazen PASL - (stop-loss na urovni 1/3 pohybu od MaxHigh po breakoutu)
        stopLoss = VstupniCena - (MaxHigh - VstupniCena)/3
    """
    result = False

    try:
        # nacteni hodnot
        df = getEOD_IB(ticker)

        # vypocet a testovani max close za 3 dny
        vclose = df['close'].iloc[-1]
        df['Max'] = df['close'].rolling(window=length).max()     # v novem sloupci vypiseme nejvyssi close za posledni 3 dny
        df['Max-1'] = df.Max.shift()
        if vclose > df['Max-1'].iloc[-1]:
           result = True

        # vypocet PASL
        # zjisteni MaxHigh z 10 dnu pred vstupem do pozice
        edate = get_entrydate(ticker)
        df['date'] = df['date'].astype('datetime64[ns]')
        df = df[df["date"] < edate]
        df['MaxHigh'] = df['high'].rolling(window=palength).max()
        MaxHigh = df['MaxHigh'].iloc[-1]

        eprice = get_entryprice(ticker)                # nacteni vstupni ceny
        pasl = round(eprice - (MaxHigh-eprice)/3, 2)

        if vclose < pasl:
            result = True

        details = ('Test vystupu %s (%s) - close:%s(%s), PASL:%s, MaxHigh:%s' %(ticker, result, vclose, df['source'].iloc[-1], pasl, MaxHigh))

    except:
        details = ('%s - chyba behem testovani vystupni podminky' % ticker)

    return result, details

def Mopull2(ticker):
    """ vystup pokud trh uzavre 3x za sebou vyse
    """
    result = False

    try:
        #nacteni hodnot
        df = getEOD_IB(ticker)

        df['com'] = df.close > df.close.shift()     # v novem sloupci vyhodnotime vyssi close nez predchozi
        r = df['com'].tail(3).eq(True).all()        # overime zda dnesni den je 3 rustovy
        if r:
            result = True
    except:
        details = ('%s - chyba behem testovani vystupni podminky' % ticker)

    return result, details

def Market(ticker):
    """ okamzity vystup
    """
    result = True
    details = ""

    return result, details

def ClosePos(ticker, length=1):
    """ vystup MKT, hodnota length urcuje pocet dnu, kdy zustaneme v pozici
    """
    result = False

    try:
        if length==0:
            result = True
            return result

        edate = get_entrydate(ticker)
        delta = np.busday_count(edate, datetime.datetime.today().strftime('%Y-%m-%d'))
        if delta == length:
            result = True
    except:
        details = ('%s - chyba behem testovani vystupni podminky' % ticker)

    return result, details

def HitPTSL(ticker, minprice=5, pt=1.15, sl=0.9):
    """ vystup pokud trh zasahne PT nebo SL na predchozi usecce a zaroven hodnota akcie klesne pod 5USD
    """
    result = False

    try:
        # nacteni vstuoni ceny
        eprice = get_entryprice(ticker)
        # nacteni hodnot posledniho baru
        df = getEOD_IB(ticker)
        vclose = df['close'].iloc[-1]
        vlow = df['low'].iloc[-1]
        vhigh = df['high'].iloc[-1]

        loss = round((eprice * sl), 2)
        profit = round((eprice * pt), 2)

        if vlow <= loss or vhigh >= profit:
            result = True
        if vclose < minprice:
            result = True

        details = ('Test vystupu %s (%s) - close:%s(%s), PT:%s/High:%s, SL:%s/Low:%s' % (ticker, result, vclose, df['source'].iloc[-1], profit, vhigh, loss, vlow))

    except:
        details = ('%s - chyba behem testovani vystupni podminky' % ticker)

    return result, details
