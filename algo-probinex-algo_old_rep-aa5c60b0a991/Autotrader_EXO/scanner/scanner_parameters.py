import datetime
from ib_insync import *
import xml.etree.ElementTree as ET

ib = IB()
ib.connect('127.0.0.1', 7497, clientId=1)

xml = ib.reqScannerParameters()
# print(len(xml), 'bytes')

tree = ET.fromstring(xml)

scanCodes = [e.text for e in tree.findall('.//scanCode')]

for item in scanCodes:
    if item.startswith('TOP'):
        print(item)

ib.disconnect()