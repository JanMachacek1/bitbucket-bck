#       Popis parametru
#
#	Enabled           - hodnoty: True / False    - aktivace /deaktivace strategie
#	Name              - volitelne jmeno (zkratka) strategie, max. 3 znaky
#	Action            - SHORT = SELL, LONG = BUY
#	OrderType         - hodnoty: MKT / LMT   - typ nakupniho prikazu
#	InputFile         - umisteni a nazev csv souboru se signaly
#	MaxOpenTrades     - maximalni pocet soucasne otevrenych pozic
#	MaxDayTrades      - maximalni pocet otevrenych pozic v jednom dni
#	MarketValue       - pridelena velikost kapitalu pro danou strategii, velikost pozice je pri vstupu automaticky vypoctena   
#	Margin            - hodnoty: True / False - povoleni pouziti marginu 
#	StopLoss          - vyse automatickeho stoplosu, pri hodnote 0 prikaz bude zadan bez stoplosu
#	ProfitTarget      - vyse automatickeho profit targetu, pri hodnote 0 prikaz bude zadan bez profit targetu
#	ExitStrategy      - cislo vystupni strategie ze souboru exits.py
#	Period            - urcuje periodu obchodovani strategie, nastaveni vyuziva externi skript
#	ExitClose         - hodnoty: True / False  - hodnota True ukonci pozice pri spusteni autotrader.py s argumentem CLOSE

# strategie Mopull limit
mpl = {	        'Enabled' : True,
		'Name' : 'MPL',
                'Action' : 'BUY',
                'OrderType' : 'LMT',
		'InputFile' : 'data/mpl.csv',
		'MaxOpenTrades' : 15,
		'MaxDayTrades' : 15,
		'MarketValue' : 10,
                'Margin' : True,
		'StopLoss' : 10,
                'ProfitTarget' : 0,
                'ExitStrategy' : 7,
                'Period' : 'D',
                'ExitClose' : True
}
# strategie Intraday Reverse
idr = {	        'Enabled' : True,
		'Name' : 'IDR',
                'Action' : 'BUY',
                'OrderType' : 'LMT',
		'InputFile' : 'data/idr.csv',
		'MaxOpenTrades' : 10,
		'MaxDayTrades' : 10,
		'MarketValue' : 10,
                'Margin' : True,
		'StopLoss' : 0,
                'ProfitTarget' : 0,
                'ExitStrategy' : 5,
                'Period' : 'D',
                'ExitClose' : True
}