##################################################################
#                                                                #
#                    ===  Summary v1.0 ===                       #
#                                                                #
##################################################################

from ib_insync import *
from datetime import datetime, date
import pandas as pd
import os
import sqlite3
from config.strategies import *
from config.settings import *
import functions.sendmail as sendmail
import datetime as dt
import numpy as np

class SummaryScreen:

    def __init__(self):
        self.ib = IB()
        self.date = date.today()
        self.filename = "reports/report-" + str(self.date) + ".html"
        self.strategy_list = []

    def clear(self):
        ''' smazani obsahu html souboru
        '''
        open(self.filename, "w").close()       

    def htmlstyle(self, myvalue):
        ''' graficka uprava vysledne tabulky             
        '''
        html = (myvalue.style
                .set_table_styles([{'selector': 'th', 'props': [('font-size', '7pt'), ('font-family', 'Verdana'), ('color', 'lightgray')]}])
                .set_properties(**{'font-size': '10pt', 'font-family': 'Verdana'}).render())
        return html

    def fill_strategylist(self):
        with open("config/strategies.py") as configfile:    
            for line in configfile:
                if "'Enabled' : True" in line:
                    sname = line.split(" =")[0]
                    self.strategy_list.append(globals()[sname])

    def savetofile(self, mytext, html):
        ''' ulozeni radku do vystupniho html souboru          
        '''
        with open(self.filename, 'a') as f:
            f.write('<p style="font-family:Verdana; color:orange; font-size:8pt">{0}</p>'.format(mytext))
            f.write(html)
    
    def get_accountsummary(self):
        ''' nacteni dostupnych financnich prostredku z IB             
        '''               
        self.ib.connect(setIB['IP'], setIB['port'], clientId = setIB['clientID'])

        accsum = self.ib.accountSummary()
        data = pd.DataFrame(accsum)
        cashvalue = data[data['tag'].isin(["FullAvailableFunds", "NetLiquidation"])]

        contract = Forex('USDCZK')

        bars = self.ib.reqHistoricalData(contract, endDateTime='', durationStr='7 D', barSizeSetting='1 day', whatToShow='MIDPOINT', useRTH=True)          
        exrate = bars[-1].close
                
        cashvalue.value = cashvalue.value.astype(float)
        cashvalue['czk'] = round(cashvalue.value * exrate,2)

        cashvalue.value = cashvalue.value.astype(str)
        cashvalue.czk = cashvalue.czk.astype(str)
        print(cashvalue)
        self.savetofile("Stav uctu", self.htmlstyle(cashvalue))  
                
        self.ib.disconnect()
        self.ib.sleep(1)
        
    def get_portfolio(self):        
        ''' nacteni a vyhodnoceni obsahu portfolia (df_portfolio) a tabulky odeslanych prikazu (df_orders) 
            vysledkem je informace o poctu otevrenych pozic vxech obchodovanych strategii 
        '''         
        self.ib.connect(setIB['IP'], setIB['port'], clientId = setIB['clientID'])
        port = self.ib.portfolio()

        df_summary = pd.DataFrame(columns=['strategy', 'positions', 'PL'])

        if len(port) != 0:
            pos = [(p.contract.symbol, p.contract.conId, p.position, p.marketPrice, p.marketValue, p.unrealizedPNL) for p in port]
            df_portfolio = pd.DataFrame(pos, columns=['ticker', 'contractId', 'position', 'marketPrice', 'marketValue', 'unrealizedPNL'])

            conn = sqlite3.connect(setsql['dbpath'])
            df_fills = pd.read_sql_query("select *, Max(Id) from orders group by ticker", conn)
            df_fills = df_fills.filter(items=['contractId', 'orderRef'])

            df_portfolio = df_portfolio.set_index('contractId')
            df_fills = df_fills.set_index('contractId')
            myportfolio = df_portfolio.join(df_fills, lsuffix='_l', rsuffix='_r')      

            myportfolio['orderRef'].fillna("Others", inplace=True)
            
            df_positions = pd.DataFrame(myportfolio.groupby('orderRef').size())
            df_positions = df_positions.rename(columns={0:"positions"})
            df_positions = df_positions.reset_index()

            df_positions['MaxTrades'] = df_positions['orderRef'].apply(lambda x: self.get_maxtrades(x))

            total = myportfolio.groupby('orderRef')
            total = total['unrealizedPNL'].sum()
            df_total = pd.DataFrame(total)
                
            df_summary = pd.merge(df_positions, df_total, on=['orderRef'])

        self.savetofile("Stav portfolia", self.htmlstyle(df_summary))
                
        self.ib.disconnect()

    def get_maxtrades(self, x, count="-"):
        if x != "Others":           
            for l in self.strategy_list:
                if x == l["Name"]:
                    count = l['MaxOpenTrades']               
        return count
    
    def get_signals(self):
        ''' nacteni aktivni strategie a zobrazi pocet signálu
        '''        
        df_signals = pd.DataFrame(columns=['strategy', 'signals'])

        for strategy in self.strategy_list:
            try:
                data = pd.read_csv(strategy['InputFile'])
                
                if not data.empty:
                    df_signals = df_signals.append({'strategy':strategy['Name'], 'signals':len(data.index)}, ignore_index=True)
                else:
                    raise               
            except:
                    df_signals = df_signals.append({'strategy':strategy['Name'], 'signals':'0'}, ignore_index=True)
                    
        self.savetofile("Signaly", self.htmlstyle(df_signals))      
            
if __name__ == "__main__":

    try:
        report = SummaryScreen()
        email = sendmail.Sender(setmail)

        report.clear()
        report.fill_strategylist()              # nacteme aktivni strategie
        report.get_accountsummary()             # ziskani informaci o stavu zustatku na uctu
        report.get_portfolio()                  # stav portfolia
        report.get_signals()                    # nacteni aktualnich signalu
   
    except Exception as e:
        print(e)
        email.sendmail('ChybaAOS', str(e), None)
    finally:
        if setmail['SendMail']:
            email.sendmail('Summary', 'AOS(IB)-Vyhodnoceni dne', r'' + report.filename)

        
        
        
            

