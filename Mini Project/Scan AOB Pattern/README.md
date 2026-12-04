# Scan Aob Pattern

Today , i am create a tool scan AOB pattern. In my tool , we only scan from where is excute access and aproved read access . In future , i will update this tool with multithreading and use yara rule for detect virus basic XD  

<p align="center">
&#x20; <img src="./photo/scanTarget.png" alt="scanTarget.png">
</p>

Target program is create a memory with api VirtualAlloc , after that we copy data in this memory and change access to excute;

<p align="center">
&#x20; <img src="./photo/test.jpeg" alt="test.jpeg">
</p>

As u can see , in my stupid tool , we still scan any process if we have correct access :DD 


