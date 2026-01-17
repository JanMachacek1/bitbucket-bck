##################################################################
#                                                                #
#                  ===  Autotrader v 1.5 ===                     #
#                                                                #
##################################################################

from ib_insync import *
from datetime import datetime
import pandas as pd
import sqlite3
import sys
from config.strategies import *
from config.settings import *
from config.exits import *
import functions.exitstrategies as exitstrategy
import functions.sendmail as sendmail

#import functions.mdatetime as mdt


class Log:
    def __init__(self, result, note, timestamp):
        self.note = note
        self.result = result
        self.timestamp = timestamp

    def __repr__(self):
        return f'{self.timestamp}: {self.note} - {self.result}' 

    def show_row(self):
        print(self)


class Autotrader:

    def __init__(self, config):
        self.ib = IB()
        self.config = config
        self.logfile = setlogfile['filename']
        self.history = []                           # seznam logu
        
        self.portfolio = []                         # seznam tickeru v celem portfoliu
        self.openpositions = []                     # seznam tickeru otevrenych pozic aktualni strategie
        self.opentrades = []                        # seznam tickeru v cekajicich prikazech
        self.sellsignals = []                       # seznam tickeru se splnenym vystupnim signalem
        self.allowedtickers = []                    # seznam tickeru splnujicich kriteria pro vstup
        
        self.availablefunds = 0                     # volne fin. prostredky
        self.totalcash = 0                          # celkovy kapital
        self.cashtype = '(csv)'                         # velikost kapitalu pouzita z csv nebo %

        self.trades = {}                            # odeslane prikazy aktualniho behu             

    def update_history(self, result, note):
        timestamp = datetime.now().strftime('%Y-%m-%d %H:%M:%S')
        self.history.append(Log(result, note, timestamp))
        self.savelog_to_file(f'{timestamp}: {note} - {result}\n')

    def savelog_to_file(self, text):
        file = open(self.logfile, "a")
        file.write(text)
        file.close

    def __repr__(self):
        return '\n'.join(list(map(lambda x: str(x), self.history))) 

    def show_history(self):
        print(self)

    def get_signals(self):
        ''' nacteni csv souboru se signaly
            pokud soubor existuje je vysledkem dataframe a seznam se signaly
        '''

        try:
            self.df_signals = pd.read_csv(self.config['InputFile'])
            if not self.df_signals.empty:
                if not 'StopLoss' in self.df_signals.columns:
                    stoploss = self.config['StopLoss']
                    if self.config['Action'] == 'BUY':
                        self.df_signals['StopLoss'] = round((self.df_signals['Price'])/100 * (100-stoploss), 2)
                    if self.config['Action'] == 'SELL':
                        self.df_signals['StopLoss'] = round((self.df_signals['Price'])/100 * (100+stoploss), 2)
                    if stoploss == 0:
                        self.df_signals['StopLoss'] = 0

                if not 'ProfitTarget' in self.df_signals.columns:
                    profittarget = self.config['ProfitTarget']
                    if self.config['Action'] == 'BUY':
                        self.df_signals['ProfitTarget'] = round((self.df_signals['Price'])/100 * (100+profittarget), 2)
                    if self.config['Action'] == 'SELL':
                        self.df_signals['ProfitTarget'] = round((self.df_signals['Price'])/100 * (100-profittarget), 2)
                    if profittarget == 0:
                        self.df_signals['ProfitTarget'] = 0
                        
                if 'Capital' in self.df_signals.columns:
                    if int(self.df_signals['Capital'].iloc[0]):
                        self.totalcash = self.df_signals['Capital'].iloc[0]

                if not 'Shares' in self.df_signals.columns:
                    self.df_signals['Shares'] = 0

        except:
            self.df_signals = pd.DataFrame(columns=['Ticker', 'Price', 'StopLoss', 'ProfitTarget'])
            
        self.signals = self.df_signals['Ticker'].tolist()
        self.update_history(f'Nove signaly: {self.signals}', self.config['Name'])
        
    def get_availablefunds(self):
        ''' nacteni dostupneho a celkoveho kapitalu
        ''' 
        self.ib.connect(setIB['IP'], setIB['port'], clientId = setIB['clientID'])
        accsum = self.ib.accountSummary()
        data = util.df(accsum)
        
        df_funds = data[data['tag'].isin(["FullAvailableFunds", "NetLiquidation"])]
        self.availablefunds = df_funds['value'].iloc[0]
        totalcash = float(df_funds['value'].iloc[1])
        currency = df_funds['currency'].iloc[1]
            
        if self.totalcash == 0:                 
            if currency != 'USD':
                
                # zvoleni spravneho FX paru
                if currency == 'EUR':
                    contract = Forex('EURUSD')
                else:
                    contract = Forex('USD'+currency)
                
                # nacteni daneho kurzu z IB
                try:
                    bars = self.ib.reqHistoricalData(contract, endDateTime='', durationStr='7 D', barSizeSetting='1 day', whatToShow='MIDPOINT', useRTH=True)          
                    exrate = bars[-1].close
                except:
                    exrate = static_exrate
            
                if currency == 'EUR':
                    totalcash = totalcash * exrate
                else:
                    totalcash = totalcash / exrate

            self.cashtype = '(%)'
            self.totalcash = round((totalcash / 100) * self.config['MarketValue'], 2)

        if self.config['Margin']:
            self.totalcash = self.totalcash * 2
        
        self.update_history(f'Ucet {currency} - prideleny kapital {self.cashtype}: {self.totalcash} USD', self.config['Name'])
        self.ib.disconnect()
        self.ib.sleep(1)
      
    def get_portfolio(self):
            
        ''' nacteni a vyhodnoceni obsahu portfolia (df_portfolio) a tabulky orders (df_orders) 
            vysledkem je seznam pozic dane strategie
        ''' 
        
        self.ib.connect(setIB['IP'], setIB['port'], clientId = setIB['clientID'])
        port = self.ib.portfolio()
        self.ib.disconnect()
        self.ib.sleep(0.5)
        
        if len(port) != 0:

            pos = [(p.contract.symbol, p.contract.conId, p.position, p.marketPrice, p.marketValue, p.unrealizedPNL) for p in port]
            self.df_portfolio = pd.DataFrame(pos, columns=['ticker', 'contractId', 'position', 'marketPrice', 'marketValue', 'unrealizedPNL'])

            self.portfolio = self.df_portfolio['ticker'].tolist()
            
            conn = sqlite3.connect(setsql['dbpath'])
            df_fills = pd.read_sql_query("select *, Max(Id) from orders group by ticker", conn)
            df_fills = df_fills.filter(items=['contractId', 'orderRef'])      

            self.df_portfolio = self.df_portfolio.set_index('contractId')
            df_fills = df_fills.set_index('contractId')
            myportfolio = self.df_portfolio.join(df_fills, lsuffix='_l', rsuffix='_r')      
            
            if not myportfolio is None:
                s = myportfolio['orderRef'] == self.config['Name']
                self.openpositions = myportfolio[s]['ticker'].tolist()   

        self.update_history(f'Otevrene {len(self.openpositions)} pozice: {self.openpositions}', self.config['Name'])

    def get_opentrades(self):
        ''' nacte tickery v cekajicich objednavkach
        '''
        self.ib.connect(setIB['IP'], setIB['port'], clientId = setIB['clientID'])
        ot = self.ib.openTrades()
        
        if ot:
            for t in ot:
                if t.order.tif != "GTC":
                    self.opentrades.append(t.contract.symbol)
        self.ib.disconnect()
        self.ib.sleep(0.5)
        
    def check_exits(self):
        ''' testovani vystupni podminky u otevrenych obchodu a pokud je splnena vytvoreni prodejnich prikazu
        '''
        selectedexit = self.config['ExitStrategy']

        if self.openpositions:
            for ticker in self.openpositions:
                result, details = exit_strategies[selectedexit](ticker)
                self.update_history(details, self.config['Name'])
                if result:
                    self.sellsignals.append(ticker)
        self.update_history(f'Vystupni signaly: {self.sellsignals}', self.config['Name'])

    def sell_positions(self, param_close, tif = 'DAY'):
        ''' nacteni hodnot pro vytvoreni a odeslani vystupnich prikazu
        '''
        if mode['offline'] and not param_close: tif = 'OPG'
           
        self.ib.connect(setIB['IP'], setIB['port'], clientId = setIB['clientID'])
                
        desc = 'EXIT-'
        if self.sellsignals:
            for ticker in self.sellsignals:
                if not ticker in self.opentrades:
                
                    # nacteni velikosti pozice z portfolia
                    df_port1 = self.df_portfolio[self.df_portfolio['ticker'].isin([ticker])]
                    quantity = df_port1['position'].iloc[0]

                    # nacteni PermID z lokalni db pro zruseni SL
                    conn = sqlite3.connect(setsql['dbpath'])
                    df_port2 = pd.read_sql_query("select *, max (id) from orders where ticker='"+ticker+"' and orderRef='"+self.config['Name']+"' group by ticker", conn)
                    oca = df_port2['permId'].iloc[0]

                    contract = Stock(ticker, 'SMART', 'USD', primaryExchange='NASDAQ')
                    trade = self.order(contract, abs(quantity), "", "", "MKT", "BUY" if quantity < 0 else "SELL", tif, oca, self.config['Name'])
                    self.trades[desc+'-'+ticker] = trade

                    self.ib.sleep(1)
                    self.openpositions.remove(ticker)
                
        for item in self.trades:
            self.update_history(f'PermID {self.trades[item].order.permId}, {self.trades[item].contract.symbol} {self.trades[item].order.action} {self.trades[item].order.tif} {self.trades[item].order.orderType} {self.trades[item].order.totalQuantity} OCA:{self.trades[item].order.ocaGroup}, {self.trades[item].orderStatus.status}', self.config['Name'])
                
        self.ib.disconnect()
        
    def check_positionscount(self):
        """ zjisti pocet volnych pozic dane strategie """

        self.update_history(f'Po prodejich otevrene {len(self.openpositions)} pozice: {self.openpositions}', self.config['Name'])
        
        self.maxopentrades = self.config['MaxOpenTrades']
        self.poscount = self.maxopentrades - len(self.openpositions)
        self.update_history(f'Pocet volnych pozic: {self.poscount}/{self.maxopentrades}', self.config['Name'])         
        
    def get_allowedtickers(self):
        """ ze seznamu vstupnich tickeru odstrani tituly obsazene v portfoliu a v cekajicich objednavkach """

        if self.signals:
            for ticker in self.signals:
                if not ticker in self.portfolio and not ticker in self.opentrades:
                    self.allowedtickers.append(ticker)
            if self.poscount <= 0: self.allowedtickers = []
            self.update_history(f'Tickery pro vstup: {self.allowedtickers}', self.config['Name'])

    def get_shares(self, ticker):
        """ ziskani poctu obchodovanych akcii z dataframe df_signals """
        shares = self.df_signals['Shares'].loc[self.df_signals['Ticker'] == ticker]
        return float(shares)

    def get_entryprice(self, ticker):
        """ ziskani vstupni ceny z dataframe df_signals """

        price = self.df_signals['Price'].loc[self.df_signals['Ticker'] == ticker]
        return float(price)

    def get_stopprice(self, ticker):
        """ ziskani hodnoty StopLoss z dataframe df_signals """
        
        stopprice = self.df_signals['StopLoss'].loc[self.df_signals['Ticker'] == ticker]
        return float(stopprice)

    def get_stop_pt(self, ticker):
        """ ziskani hodnoty StopLoss a ProfitTarget z dataframe df_signals """
        
        sl = self.df_signals['StopLoss'].loc[self.df_signals['Ticker'] == ticker]
        pt = self.df_signals['ProfitTarget'].loc[self.df_signals['Ticker'] == ticker]
        return float(sl), float(pt)
    
    def order(self, contract, quantity, limit_price, stop_price, order_type, action, tif, oca, strategy):
        self.ib.qualifyContracts(contract)
        order = Order(orderType=order_type, action=action, totalQuantity=quantity, lmtPrice=limit_price, auxPrice=stop_price, tif=tif, ocaGroup=oca, orderRef=strategy)
        trade = self.ib.placeOrder(contract, order)
        return trade
    
    def create_bracket(self, order_id, order_type, quantity, action, limit_price, aux_price, parentId, tif, transmit, strategy):
        order = Order()
        order.orderId = order_id
        order.orderType = order_type
        order.totalQuantity = quantity
        order.action = action
        order.lmtPrice = limit_price
        order.auxPrice = aux_price
        order.parentId = parentId
        order.tif = tif
        order.transmit = transmit
        order.orderRef = strategy
        return order

    def bracketorder(self, contract, quantity, stop_price, profit_price, limit_price, ordertype, action, tif, strategy):
        self.ib.qualifyContracts(contract)
        orderID = self.ib.client.getReqId()
        bracketOrder = []
        entry_order = self.create_bracket(orderID, ordertype, quantity, action, "" if tif == "LMT" else limit_price, '', '', tif, 0, strategy)
        bracketOrder.append(entry_order)
        parentID = orderID
        if stop_price != 0:
            orderID += 1
            stop_order = self.create_bracket(orderID, 'STP', quantity, "SELL" if action == "BUY" else "BUY", '', stop_price, parentID, 'GTC', 1, strategy)
            bracketOrder.append(stop_order)
        if profit_price != 0:
            orderID += 1
            profit_order = self.create_bracket(orderID, 'LMT', quantity, "SELL" if action == "BUY" else "BUY", profit_price, '', parentID, 'GTC', 1, strategy)
            bracketOrder.append(profit_order)              
        return bracketOrder
    
    def placeorders_offline(self):
        ''' omezi pocet tickeru pro nakup podle hodnoty MaxDayTrades a odesle nakupni objednavky do TWS
        '''
                
        self.ib.connect(setIB['IP'], setIB['port'], clientId = setIB['clientID'])
        
        if len(self.allowedtickers) == 0:
            self.update_history(f'Dnes novou pozici neotvirame', self.config['Name'])
        else:
            self.allowedtickers = self.allowedtickers[:self.poscount]
            self.maxdaytrades = self.config['MaxDayTrades']
            if self.maxdaytrades < self.poscount:
                self.allowedtickers = self.allowedtickers[:self.maxdaytrades]
            for ticker in self.allowedtickers:
                desc = 'ENTRY'
                contract = Stock(ticker, 'SMART', 'USD', primaryExchange='NASDAQ')

                price = self.get_entryprice(ticker)
                quantity = (self.totalcash/self.maxopentrades) // price

                cust_quantity = self.get_shares(ticker)
                if cust_quantity > 0 and cust_quantity < quantity:
                    quantity = cust_quantity

                if quantity > 0:
                    
                    stop_price, profit_price = self.get_stop_pt(ticker)
                    if stop_price == 0 and profit_price == 0:
                        trade = self.order(contract, quantity, price if self.config['OrderType'] == "LMT" else "", "", self.config['OrderType'], self.config['Action'], "OPG" if self.config['OrderType'] == "MKT" else "DAY", "", self.config['Name'])
                        self.trades[desc+'-'+ticker] = trade 
                    else:
                        bracketOrder = self.bracketorder(contract, quantity, stop_price, profit_price, price, self.config['OrderType'], self.config['Action'], "OPG" if self.config['OrderType'] == "MKT" else "DAY", self.config['Name'])
                        
                        for order in bracketOrder:
                            trade = self.ib.placeOrder(contract, order)
                            self.ib.client.getReqId()                               
                                
                            self.trades[desc+'-'+ticker] = trade   
                            desc += 'SL'
                            
                    while trade.order.permId == 0:
                        self.ib.sleep(1)
                else:
                    self.update_history(f'Na otevreni pozice neni dostatek kapitalu.', self.config['Name'])    
                
        for item in self.trades:                  
            self.update_history(f'PermID {self.trades[item].order.permId}, {self.trades[item].contract.symbol} {self.trades[item].order.action} {self.trades[item].order.tif} {self.trades[item].order.orderType} {self.trades[item].order.totalQuantity}, {self.trades[item].orderStatus.status}', self.config['Name'])
            if not self.trades[item].order.ocaGroup and not self.trades[item].orderStatus.status == 'Cancelled':
                self.saveorder(item)
        self.ib.disconnect()        

    def placeorders_online(self):
        ''' omezi pocet tickeru pro nakup podle hodnoty MaxDayTrades a odesle nakupni objednavky do TWS
        '''
        sl_trades = {}
        stop_price = 0
        
        self.ib.connect(setIB['IP'], setIB['port'], clientId = setIB['clientID'])
        
        if len(self.allowedtickers) == 0:
            self.update_history(f'Dnes novou pozici neotvirame', self.config['Name'])
        else:
            self.allowedtickers = self.allowedtickers[:self.poscount]
            self.maxdaytrades = self.config['MaxDayTrades']
            if self.maxdaytrades < self.poscount:
                self.allowedtickers = self.allowedtickers[:self.maxdaytrades]
            for ticker in self.allowedtickers:
                desc = 'ENTRY'
                contract = Stock(ticker, 'SMART', 'USD', primaryExchange='NASDAQ')                

                price = self.get_entryprice(ticker)
                quantity = (self.totalcash/self.maxopentrades) // price

                if quantity > 0:
                    
                    stop_price, profit_price = self.get_stop_pt(ticker)
                    if stop_price == 0 or self.config['OrderType'] == "MKT":
                        trade = self.order(contract, quantity, price if self.config['OrderType'] == "LMT" else "", "", self.config['OrderType'], self.config['Action'], "DAY", "", self.config['Name'])
                        self.trades[desc+'-'+ticker] = trade                   
                    else:
                        bracketOrder = self.bracketorder(contract, quantity, stop_price, profit_price, price, self.config['OrderType'], self.config['Action'], "OPG" if self.config['OrderType'] == "MKT" else "DAY", self.config['Name'])
                        for order in bracketOrder:                           
                            trade = self.ib.placeOrder(contract, order)
                            self.trades[desc+'-'+ticker] = trade   
                            desc += 'SL'              
                    self.ib.sleep(1)
                else:
                    self.update_history(f'Na otevreni pozice neni dostatek kapitalu.', self.config['Name']) 
                
        if stop_price != 0 and self.config['OrderType'] == "MKT":

            isPendingOrder = True
            i = 0
            while isPendingOrder:
                i += 1
                self.ib.sleep(1)
                isPendingOrder = False
                for item in self.trades:
                    if self.trades[item].isActive() and self.trades[item].order.orderType == "MKT":
                        isPendingOrder = True             
                        break
                    desc = 'SL'                   
                    contract = Stock(self.trades[item].contract.symbol, 'SMART', 'USD', primaryExchange='NASDAQ')
                    
                    action = "SELL" if self.trades[item].order.action == "BUY" else "BUY"
                    stopprice = round((self.trades[item].orderStatus.avgFillPrice)/100 * (100-stop_price), 2)
                    if action == 'BUY':
                        stopprice = round((self.trades[item].orderStatus.avgFillPrice)/100 * (100+stop_price), 2)

                    trade = self.order(contract, self.trades[item].order.totalQuantity,"", stopprice, "STP", action, "GTC", self.trades[item].order.permId, self.config['Name'])
                    self.ib.sleep(1)
                    sl_trades[desc+'-'+ticker] = trade 
                    
                    
        self.trades.update(sl_trades)        
        for item in self.trades:
            self.update_history(f'PermID {self.trades[item].order.permId}, {self.trades[item].contract.symbol} {self.trades[item].order.action} {self.trades[item].order.tif} {self.trades[item].order.orderType} {self.trades[item].order.totalQuantity}, {self.trades[item].orderStatus.status}', self.config['Name'])
            if not self.trades[item].order.ocaGroup and not self.trades[item].orderStatus.status == 'Cancelled':
                self.saveorder(item)
        self.ib.disconnect() 
    
    def saveorder(self, item):
        ''' zapis objednavky do databaze
        '''
        conn = sqlite3.connect("data/tradebook.db3")
        cur = conn.cursor()
        cur.execute("""
                INSERT INTO
                orders
                (contractId, ticker, orderRef, permId, action, quantity, price, orderType, tif, status, timestamp)
                VALUES
                (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, CURRENT_TIMESTAMP)""",  (self.trades[item].contract.conId, self.trades[item].contract.symbol, self.trades[item].order.orderRef, self.trades[item].order.permId, self.trades[item].order.action, self.trades[item].order.totalQuantity, self.trades[item].order.lmtPrice, self.trades[item].order.orderType, self.trades[item].order.tif, self.trades[item].orderStatus.status,))
        conn.commit()
        cur.close()
        conn.close()
    
    def preprocess_signals(self, strategy_name):
        ''' zpracováni signalu pred exekuci
        '''

        if strategy_name == 'MPL':

            amibroker_signal_path = 'C:/Algo/Signals/amb_signals_mpl.csv'

            try:
                signals = pd.read_csv(amibroker_signal_path, sep=',')

            except ValueError as e:
                print(f'Chyba pri nacitani souboru se signaly. Beh skriptu bude ukoncen.')

            # Create and archive final signals
            archive_date = datetime.today().strftime('%Y%m%d')
            print('Dumping signals for MPL ...')
            autotrader_signal_path = 'C:/Algo/Autotrader/data/mpl.csv'
            autotrader_archive_path = f'C:/Algo/Autotrader/data/_archive/{archive_date}_mpl.csv'
            signals.to_csv(autotrader_signal_path, sep=',', encoding='utf-8', index=False)
            # archive the same CSV with todays date
            signals.to_csv(autotrader_archive_path, sep=',', encoding='utf-8', index=False)
            print('All done.')

        if strategy_name == 'IDR':
            
            amibroker_signal_path = 'C:/Algo/Signals/amb_signals_idr.csv'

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

            print('Connecting to IB API ...')
            self.ib.connect(setIB['IP'], setIB['port'], clientId = setIB['clientID'])
            print('Connected!')

            print('Downloading opening prices ...')
            for ticker in tickers:
                contract = Stock(ticker, 'SMART', 'USD', primaryExchange='NASDAQ')

                try:
                    self.ib.reqHeadTimeStamp(contract, whatToShow='TRADES', useRTH=True)

                    bars = self.ib.reqHistoricalData(
                        contract,
                        endDateTime='',
                        durationStr='1 D',
                        barSizeSetting='1 day',
                        whatToShow='TRADES',
                        useRTH=True,
                        formatDate=1)

                    # convert bars object to pandas dataframe
                    data = util.df(bars)
                    
                    # find the ticker index
                    idx = signals.index[signals['Ticker'] == ticker].tolist()
                    # update the signals dataframe with the opening price
                    signals.at[idx[0], 'Open'] = data['open'].iloc[0]

                except ValueError as e:
                    print(f'Chyba behem cteni hist. dat z IB pro akcii {ticker}')

            print('Disconnecting from IB API ...')
            self.ib.disconnect()
            print('Disconnected!')

            date_today = datetime.today().strftime('%m/%d/%Y')
            archive_date = datetime.today().strftime('%Y%m%d')
            signals['Date'] = date_today
            signals['Price'] = signals['Open'] - signals['ATR']

            print('Dumping signals for IDR ...')
            autotrader_signal_path = 'C:/Algo/Autotrader/data/idr.csv'
            autotrader_archive_path = f'C:/Algo/Autotrader/data/_archive/{archive_date}_idr.csv'
            signals.to_csv(autotrader_signal_path, sep=',', encoding='utf-8', index=False)
            # archive the same CSV with todays date
            signals.to_csv(autotrader_archive_path, sep=',', encoding='utf-8', index=False)
            print('All done.')

        
if __name__ == "__main__":
    
    strategy_list = []
    daylog = ''
    param_close = False

    if len(sys.argv) > 1:
        if sys.argv[1] == "CLOSE":
            param_close = True
            
    try:
        #bd = mdt.MarketDateTime()                               
        #if bd.isBusinessDay():                                # zde se testuje, zda-li je dnes obchodni den
        if True:
            
            with open("config/strategies.py") as configfile:    
                for line in configfile:
                    if "'Enabled' : True" in line:
                        sname = line.split(" =")[0]
                        strategy_list.append(globals()[sname])
                       
        for strategy in strategy_list:
            if param_close and not strategy['ExitClose']: # pokud jsme spustili s parametrem CLOSE a uvedena strategie s close nepracuje preskocime na další
                continue
            
            aos = Autotrader(strategy)
            email = sendmail.Sender(setmail)
            
            # sekce pro preprocessing signalu (pouze pri vstupech)
            if not param_close:
                strat_name = strategy.get('Name')
                print(f'Pre-processing signals for strategy {strat_name} ...')
                aos.preprocess_signals(strat_name)
                print('Pre-processing done.')
            
            # nacteme dulezite informace o portfoliu
            aos.get_signals()                     # nacteme signaly z csv souboru
            aos.get_availablefunds()              # pridelime strategii kapital
            aos.get_portfolio()                   # nacteme z IB pozice vybrane strategie
            aos.get_opentrades()                  # nacteme z IB cekajici prikazy vybrane strategie 
            
            # vystupy - pokud spusteno s parametrem CLOSE
            if param_close:
                aos.check_exits()                     # test vystupnich signalu
                aos.sell_positions(param_close)       # odeslani vystupnich prikazu na close
                aos.update_history(f'Rezim CLOSE (pouze ukonceni pozic)', aos.config['Name'])
                aos.show_history()
                daylog += str(aos)
                continue

            # vstupy - sekce pro otevreni novych pozic (spusteno bez parametru CLOSE)
            aos.check_positionscount()              # overime zda mame misto pro novou pozici
            aos.get_allowedtickers()                # vybere tickery pro vstup do pozice
          
            if mode['offline']:                     # odeslani prikazu, rezim nastavujeme v konfiguraci
                aos.placeorders_offline()               
            else:
                aos.placeorders_online()

            aos.show_history()                      # vypise na obrazovku prubeh aktualniho behu
            daylog += str(aos)                      # vytvori denni souhrn
            
    except Exception as e:
        aos.update_history(f'Behem provadeni skriptu doslo k chybe : {e}', aos.config['Name'])
        print(e)
        email.sendmail('ChybaAOS', str(e), None)
    finally:
        if len(strategy_list) !=0:
            aos.update_history(f'Konec pripravy prikazu', 'AOS')
            if setmail['SendMail']:
                email.sendmail('Denni prubeh autotraderu', daylog, None)
        else:
            print("Nebyla vybrana zadna strategie")



