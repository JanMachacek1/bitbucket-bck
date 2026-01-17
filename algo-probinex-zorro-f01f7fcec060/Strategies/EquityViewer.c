#define FILENAME "TestSaveEquities"

int NumComponents = 0;

function run()
{
	set(PLOTNOW,LOGFILE);
	BarPeriod = 60;
	
	if(is(INITRUN))
	{
		int recordsHeader = dataParse(1, "0sss,ssss", strf("%s%s%s","Log\\", FILENAME, "_hdr.csv"));
		if(recordsHeader <= 0)
		{
			printf("\n[Script]: Error! Header file broken or not found");
			quit("Exiting...");
		}
		
		NumComponents = atoi(dataStr(1,0,0));
		if(NumComponents <= 0)
		{
			printf("\n[Script]: Error! Zero number of components in header file");
			quit("Exiting...");
		}
		printf("\n[Script]: Number of components: %d", NumComponents);
		
		int recordsData = dataLoad(2, strf("%s%s%s","Log\\", FILENAME, ".crv"), NumComponents+1);
		if(recordsData <= 0)
		{
			printf("\n[Script]: Error! Data file broken or not found");
			quit("Exiting...");
		}
		printf("\n[Script]: Data records read: %d", recordsData);
	}
	
	if(!is(LOOKBACK))
	{
		int i;
		for(i=1; i<=NumComponents; i++)
		{
			var val = dataVar(2, Bar-StartBar, i);
			plot(strf("%s %s", dataStr(1,i,0), dataStr(1,i,2)), val, AXIS2, color(i*3, YELLOW, GREEN, RED, BLUE));
			//if(is(EXITRUN))
				//printf("\n%s %s", dataStr(1,i,0), dataStr(1,i,2));
		}
	}
}