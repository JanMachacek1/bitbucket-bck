int PIN = 0;
void click(int row,int col)
{
  sound("click.wav");
  PIN = atoi(panelGet(0,0));
}

void enterPin()
{
  PIN = 0;
  panel(1,4,GREY,30);
  print(TO_PANEL,"Enter PIN");
  panelSet(0,0,"",0,1,2);
  panelMerge(0,0,1,3);
  panelSet(0,3,"Ok",ColorPanel[3],1,4);
  while(!PIN) wait(0);
  panel(0,0,0);
  printf("\nCode: %i",PIN);
}

function main()
{
	enterPin();
	int pinRef = ymd(wdate(NOW));
	printf("\nRef: %d", pinRef);
	while(wait(100));
}