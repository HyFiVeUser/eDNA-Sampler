class DummyPin:
    def __init__(self):
        pass
    
    def init(self, mode=-1, pull=-1, *, value=None, drive=0, alt=-1):
        return None
    
    def value(self, x = None):
        if x == None:
            return 0
        return None
    
    def __call__(self, x = None):
        return None
    
    def on(self):
        pass

    def off(self):
        pass

    def irq(self, handler=None, trigger=None, *, priority=1, wake=None, hard=False):
        return None
    
    def low(self):
        pass

    def high(self):
        pass

    def mode(self, mode=None):
        pass
    
    def pull(self, pull=None):
        pass
    
    def drive(self, drive=None):
        pass

    def toggle(self):
        pass