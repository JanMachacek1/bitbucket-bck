
function run()
{
	set(NOLOCK);
	BarPeriod = 1;
	LookBack = 0;
	History = "C:\\Algo_misc\\CryptoHistory\\t6Fut\\*.t6";
	asset("BTCUSDT");
	T6 candle;
	candle.time = wdate(0)-0.0000001;
	candle.fHigh = priceHigh();
	candle.fLow = priceLow();
	candle.fOpen = priceOpen();
	candle.fClose = priceClose();
	//dataSort(1);
	//dataSave(1, "RecordTest.t6");
	file_appendfront("C:\\Algo_misc\\CryptoHistory\\RecordTest.t6", &candle, sizeof(candle));
	//printf("\n%s", strdate(HMS, wdate(0)-0.0000001));
	
	//printf("\n%f", second(wdate(0)-0.0000001));
}