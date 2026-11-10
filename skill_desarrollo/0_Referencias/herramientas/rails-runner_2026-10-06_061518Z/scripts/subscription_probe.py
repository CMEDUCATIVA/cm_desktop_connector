import asyncio,json
from lightrag.api.routers.bimnemo_assistant_routes import create_bimnemo_assistant_routes, SubscriptionRequest
request = SubscriptionRequest(provider='openai', model='gpt-5.6-sol', messages=[{'role':'user','content':'Responde OK.'}])
route = create_bimnemo_assistant_routes().routes[0]
async def main():
 try:
  result=await route.endpoint(request,'op_cmeducativa'); print(json.dumps(result,ensure_ascii=False))
 except Exception as e:
  print(json.dumps({'error':getattr(e,'detail',str(e))},ensure_ascii=False))
asyncio.run(main())
