import asyncio
import websockets
import threading

connected_clients = set()

async def handler(websocket):
    connected_clients.add(websocket)
    try:
        async for message in websocket:
            print(f"\n[Rocket/Pad]: {message}")
    except websockets.exceptions.ConnectionClosed:
        pass
    finally:
        connected_clients.remove(websocket)

async def broadcast(message):
    if connected_clients:
        print(f"\n[Server] Broadcasting: {message}")
        await asyncio.gather(*(client.send(message) for client in connected_clients))

def input_thread(loop):
    while True:
        cmd = input("\nEnter 'L' to initiate 20-second launch sequence: ")
        if cmd.strip().upper() == 'L':
            asyncio.run_coroutine_threadsafe(broadcast("LAUNCH"), loop)

async def main():
    server = await websockets.serve(handler, "localhost", 8765)
    print("WebSocket Server running on ws://localhost:8765")
    print("Forward this port using: ngrok http 8765")
    
    loop = asyncio.get_running_loop()
    threading.Thread(target=input_thread, args=(loop,), daemon=True).start()
    
    await server.wait_closed()

if __name__ == "__main__":
    asyncio.run(main())