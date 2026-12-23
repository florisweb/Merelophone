#Apparaatjes verbinden via Wifi met server (méér dan een moeten dit kunnen)
    #Wachtwoord invoeren later toevoegen
    #In server kunnen checken dat ze beiden verbonden zijn
#Websockets server manier
#Protocol schrijven (betekenis geven aan wat je zegt/doet, bvb knopje drukken = deze boodschap)

#https://pypi.org/project/websockets/ 

import asyncio
from websockets.asyncio.server import serve

async def echo(websocket):
    async for message in websocket:
        print (message)
        await websocket.send(message)

async def main():
    server = await serve(echo, "0.0.0.0", 8081)
    await server.serve_forever()

asyncio.run(main())