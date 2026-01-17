# parametry emailu
# SendMail - False / True - urcuje zda system odesila emaily
# SmtpServer, FromAddress, Password - nastavení serveru a autorizace odchozi posty
# ToAdress - cilovy email
setmail = {
        'SendMail' : False,
        'FromAddress' : 'muj@email.cz',
        'Password' : 'heslo_k_emailu',
        'ToAddress' : 'muj@email.cz',
        'SmtpServer' : 'nazev_smtp_serveru'
}
# cesta k databazi
setsql = {
        'dbpath' : 'data/tradebook.db3'
}
# nazev soubory s logy systemu
setlogfile = {
        'filename' : 'autotrader.log'
}
# rezim spusteni
mode = {
        'offline' : False
}
# parametry pripojeni IB
setIB = {
        'IP' : '127.0.0.1',
        'port' : 7496,
        'clientID' : 11
}
# kurz pro prepocet kapitalu, pouzije se v pripade chyby nacteni kurzu z IB
static_exrate = 21.0

# nastaveni cesty kam AmiBroker uklada soubory projektu 
amibroker = {'ProjectPath' : 'C:/Algo/Signals/'}

# uprava nazvu tickeru pro IB
tickers = {"-":" "}
