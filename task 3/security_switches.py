def toggle(start):
    if switchs[start]==1:
        switchs[start]=0
    else:
        switchs[start]=1
    toggles.append(start+1)
def solve(start,count):
    if count==1:
        toggle(start)
        return
    else :
        if switchs[start+1]==1:
            if start+2==len(switchs):
                toggle(start)
                solve(start+1,len(switchs)-start-1)
                return
            else:
                for i in range(start+2, start+count):
                    if switchs[i] == 1:
                         solve(i,len(switchs    )-i)
                toggle(start)
                solve(start+1,len(switchs)-start-1)
                return
        else:
            solve(start+1,len(switchs)-start-1)
            toggle(start)
            solve(start+1,len(switchs)-start-1)
def  turnOffSwitches(n):
    global switchs
    global toggles
    switchs=[1]*n
    toggles=[]
    solve(0,n)
    return len(toggles),toggles

