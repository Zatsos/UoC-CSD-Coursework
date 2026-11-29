// let weakPass=false;  //Initialize with true so a blank password at first won't work.
// let lat;
// let lon;
//
// document.getElementById('updateButton').addEventListener('click', function(event) {
//     if(weakPass){
//         event.preventDefault();
//         return;
//     }
//     event.preventDefault();
//     console.log("Updating!");
//     updatePOST();
// });
//
// function getValues(){
//     var xhr = new XMLHttpRequest();
//     xhr.open('GET', '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/returnLoggedValues', true);
//     xhr.setRequestHeader('Content-Type', 'application/json');
//     xhr.onreadystatechange = function() {
//         if (xhr.readyState === 4 && xhr.status === 200) {
//             var response = JSON.parse(xhr.responseText);
//             for (var key in response) {
//                 if (response.hasOwnProperty(key)) {
//                     if (key === "gender") {
//                         var genderRadios = document.getElementsByName("gender");
//                         for (var i = 0; i < genderRadios.length; i++) {
//                             if (genderRadios[i].value === response[key]) {
//                                 genderRadios[i].checked = true;
//                             }
//                         }
//                     }
//                     else if(key=== "password"){
//                         document.getElementById('password2').value=response[key];
//                     }
//                     else if (key === "country") {
//                         var countrySelect = document.getElementById("country");
//                         countrySelect.value = response[key];
//                     }
//                     else if(key === "lat"){
//                         lat=response[key];
//                     }
//                     else if(key === "lon"){
//                         lon=response[key];
//                     }
//                     else if(key === "catkeeper"){
//                         var catkeeper = document.getElementById("catkeeper");
//                         catkeeper.checked = response[key];
//                     }
//                     else if(key === "dogkeeper"){
//                         var dogkeeper = document.getElementById("dogkeeper");
//                         dogkeeper.checked = response[key];
//                     }
//                     else {
//                         var elem = document.getElementById(key);
//                         if (elem) {
//                             elem.value = response[key];
//                         }
//                     }
//                 }
//             }
//         }
//     }
//     xhr.send();
// }
//
// document.getElementById("property").addEventListener("change", handleAccommodationChange);
//
// document.getElementById("country").addEventListener("change", resetMap);
// document.getElementById("city").addEventListener("change", resetMap);
// document.getElementById("address").addEventListener("change", resetMap);
//
// document.getElementById("showMap").addEventListener("click", createMap);
// document.getElementById("verifyLocation").addEventListener("click", verifyLocation);
//
// /**!!Functions!!**/
//
// function checkPasswordStrength() {
//     const password = document.getElementById('password2').value;
//     const message = document.getElementById('passStrengthMsg');
//     const prohibitedWords = ['cat', 'dog', 'gata', 'skulos'];
//     let strongRegex = new RegExp('(?=.*[a-z])(?=.*[A-Z])(?=.*[0-9])(?=.*[!@#\$%\^&\*])');
//
//     for (let word of prohibitedWords) {
//         if (password.includes(word)) {
//             message.innerText = 'Password contains a prohibited sequence.';
//             message.style.color='crimson';
//             message.style.visibility='visible';
//             weakPass=true;
//             return;
//         }
//     }
//
//     let totalDigits=0;
//     for(let i=0; i<password.length; i++){
//         for(let j=0; j<10; j++){
//             if(password.charAt(i)===j.toString()){
//                 totalDigits++;
//                 break;
//             }
//         }
//     }
//     if(totalDigits>=password.length/2){
//         message.innerText = 'Weak Password.';
//         message.style.color='crimson';
//         message.style.visibility='visible';
//         weakPass=true;
//         return;
//     }
//
//
//     if(strongRegex.test(password)){
//         message.innerText = 'Strong Password.';
//         message.style.visibility='visible';
//         message.style.color='green';
//         weakPass=false;
//         return;
//     }
//
//     message.innerText = 'Medium password.';
//     message.style.visibility='visible';
//     message.style.color='gray';
//     weakPass=false;
// }
//
// function handleAccommodationChange() {
//     const petAccommodation = document.getElementById("petAccommodation");
//     const catKeeper = document.getElementById("catKeeper");
//     const catPrice = document.getElementById("catPriceWindow");
//
//     if (petAccommodation.value === "Outdoor") {
//         catKeeper.checked = false;
//         document.getElementById('catPrice').value='0';
//         catKeeper.disabled = true;
//         catPrice.style.display = "none";
//     } else {
//         catKeeper.disabled = false;
//         document.getElementById('catPrice').value='8';
//         catPrice.style.display = "block";
//     }
// }
//
// async function verifyLocation() {
//     const encodedAddress = encodeURIComponent(document.getElementById("address").value);
//     const encodedCity = encodeURIComponent(document.getElementById("city").value);
//     const encodedCountry = encodeURIComponent(document.getElementById("country").value);
//     const message = document.getElementById("locationMessage");
//
//     const options = {
//         method: 'GET',
//         url: 'https://forward-reverse-geocoding.p.rapidapi.com/v1/forward',
//         params: {
//             format: 'json',
//             //street: encodedAddress,
//             street: document.getElementById("address").value,
//             city: encodedCity,
//             country: encodedCountry,
//             'accept-language': 'en',
//             polygon_threshold: '0.0'
//         },
//         headers: {
//             'X-RapidAPI-Key': 'e74ef35b8bmshae0f4a60bb0f667p13c513jsn2576b6b18254',
//             'X-RapidAPI-Host': 'forward-reverse-geocoding.p.rapidapi.com'
//         }
//     };
//
//     try {
//         const response = await axios.request(options);
//         const result = response.data;
//
//         if (result && result.length > 0) {
//             const location = result[0];
//             if (location.display_name.includes("Heraklion") && location.display_name.includes("Crete")) {
//                 message.textContent = "Location verified in Heraklion, Crete.";
//                 lon = location.lon;
//                 lat = location.lat;
//                 document.getElementById("showMap").disabled = false;
//             } else {
//                 message.textContent = "Service is only available in Heraklion, Crete.";
//                 document.getElementById("showMap").disabled = true;
//             }
//         } else {
//             message.textContent = "Location not found. Please check your address.";
//             document.getElementById("showMap").disabled = true;
//         }
//     } catch (error) {
//         document.getElementById("showMap").disabled = true;
//         message.textContent = "An error occurred while verifying the location.";
//     }
// }
//
// function createMap() {
//     //Remove previous map instances if any
//     document.getElementById('map').innerHTML = "";
//
//     const transformedCoords = ol.proj.transform([lon, lat], 'EPSG:4326', 'EPSG:3857');
//
//     //Create the map
//     const map = new ol.Map({
//         target: 'map',
//         layers: [
//             new ol.layer.Tile({
//                 source: new ol.source.OSM()
//             })
//         ],
//         view: new ol.View({
//             center: transformedCoords,
//             zoom: 10
//         })
//     });
//
//     const marker = new ol.Feature({
//         geometry: new ol.geom.Point(transformedCoords)
//     });
//
//     //Make Vector source
//     const vectorSource = new ol.source.Vector({
//         features: [marker]
//     });
//
//     //Make Vector layer
//     const markerVectorLayer = new ol.layer.Vector({
//         source: vectorSource,
//     });
//
//     //Add Vector layer to map
//     map.addLayer(markerVectorLayer);
//     document.getElementById("map").style.height = '200px';
//     document.getElementById("map").style.width = '200px';
// }
//
// function resetMap() {
//     document.getElementById('map').innerHTML = "";
//     document.getElementById('map').style.height = '0';
//     document.getElementById('map').style.width = '0';
//     document.getElementById('showMap').disabled = true;
// }
//
// function getSelectedGenderValue() {
//     let radios = document.getElementsByName('gender');
//     for (let i = 0; i < radios.length; i++) {
//         if (radios[i].checked) {
//             return radios[i].value;
//         }
//     }
//     return null;
// }
//
// function updatePOST(){
//     var xhr = new XMLHttpRequest();
//     xhr.open("POST", '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/returnLoggedValues', true);
//     xhr.setRequestHeader("Content-Type", "application/json");
//     var jsonData = JSON.stringify({
//         "username": document.getElementById('username').value,
//         "password": document.getElementById('password2').value,
//         "firstname": document.getElementById('firstname').value,
//         "lastname": document.getElementById('lastname').value,
//         "birthdate": document.getElementById('birthdate').value,
//         "gender": getSelectedGenderValue(),
//         "job": document.getElementById('job').value,
//         "country": document.getElementById('country').value,
//         "city": document.getElementById('city').value,
//         "address": document.getElementById('address').value,
//         "lat": lat,
//         "lon": lon,
//         "telephone": document.getElementById('telephone').value,
//         "personalpage": document.getElementById('personalpage').value,
//         "property": document.getElementById('property').value,
//         "propertydescription": document.getElementById('propertydescription').value,
//         "catkeeper": document.getElementById('catkeeper').checked,
//         "dogkeeper": document.getElementById('dogkeeper').checked,
//         "dogprice": (document.getElementById('dogkeeper').checked ? document.getElementById('dogprice').value : 0),
//         "catprice": (document.getElementById('catkeeper').checked ? document.getElementById('catprice').value : 0)
//     });
//     xhr.onreadystatechange = function () {
//         if (xhr.readyState === 4 && xhr.status === 200) {
//             console.log("Update done!");
//         }
//     };
//     var data = JSON.stringify({
//         "username": document.getElementById('username').value
//     });
//     xhr.send(jsonData);
// }