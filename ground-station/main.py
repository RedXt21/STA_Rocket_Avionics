from fastapi import FastAPI

app = FastAPI()

@app.get("/")
async def root():
    return {"message": "Ground Station API is running"}